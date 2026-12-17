#!/usr/bin/env python3
"""Banc hôte isolé, Python 3.12 (audioop C de référence, non embarqué).

Entrée: ../pcm-compact/zulu_pcm.c et .h du Garage, pas les WAV maîtres.
Sortie: CSV détaillé + JSON comparatif. Rien n'est écrit dans la banque.
"""
import argparse
import audioop
import ctypes
import csv
import hashlib
import json
import math
import pathlib
import random
import statistics
import struct
import subprocess
import tempfile
import time
import zlib

HEADER = struct.Struct("<hBB")  # predictor, step index, reserved (0)
BLOCK = 256
# Lossless per-asset delta modulo 65536 keeps all PCM16 exactly.
def pack16(values):
    return struct.pack("<" + "h"*len(values), *values)

def unpack16(raw):
    return struct.unpack("<" + "h"*(len(raw)//2), raw)

def delta16(values):
    prev = 0
    out = []
    for value in values:
        out.append((value-prev+32768)%65536-32768)
        prev = value
    return pack16(out)

def undelta16(raw):
    prev = 0
    out = []
    for delta in unpack16(raw):
        prev = (prev+delta+32768)%65536-32768
        out.append(prev)
    return pack16(out)

def encode_lossless(raw, delta=False):
    variants = [(0, raw), (1, zlib.compress(raw, 9))]
    if delta:
        variants.append((2, zlib.compress(delta16(unpack16(raw)), 9)))
    return min(variants, key=lambda x: len(x[1]))

def decode_lossless(codec, payload):
    if codec == 0:
        return payload
    if codec == 1:
        return zlib.decompress(payload)
    if codec == 2:
        return undelta16(zlib.decompress(payload))
    raise ValueError("codec")

def encode_adpcm(values):
    # Independent blocks, predictor encoded exactly; each block resets index.
    # This is a private benchmark wire format (audioop nibble order), NOT WAV/IMA.
    chunks=[]
    for start in range(0,len(values),BLOCK):
        block=values[start:start+BLOCK]
        rest=list(block[1:])
        if len(rest)%2: rest.append(rest[-1])
        code, _ = audioop.lin2adpcm(pack16(rest),2,(block[0],0))
        chunks.append(HEADER.pack(block[0],0,0)+code)
    return b"".join(chunks)

def decode_adpcm(data, frames):
    out=[]
    offset=0
    for start in range(0,frames,BLOCK):
        n=min(BLOCK,frames-start)
        predictor,index,reserved=HEADER.unpack_from(data,offset)
        offset+=HEADER.size
        count=(n-1+1)//2
        if reserved or index>88 or offset+count>len(data): raise ValueError("block")
        raw,_=audioop.adpcm2lin(data[offset:offset+count],2,(predictor,index))
        offset+=count
        out.append(pack16([predictor])+raw[:(n-1)*2])
    if offset!=len(data): raise ValueError("length")
    return b"".join(out)

def snr(reference, decoded):
    errors=[int(a)-int(b) for a,b in zip(reference,decoded,strict=True)]
    power=sum(int(a)**2 for a in reference)
    err=sum(e*e for e in errors)
    return (None if not err or not power else 10*math.log10(power/err),
            math.sqrt(err/len(errors)),max(map(abs,errors)))

def load_bank(src, temp):
    c=src/"zulu_pcm.c"
    header=src/"zulu_pcm.h"
    subprocess.run(["cc","-O2","-std=c99","-Wall","-Wextra","-Werror",
                    "-shared","-fPIC",str(c),"-o",str(temp/"bank.so")],check=True)
    lib=ctypes.CDLL(str(temp/"bank.so"))
    class Entry(ctypes.Structure):
        _fields_=[("id",ctypes.c_char*32),("cycle_offset",ctypes.c_uint32),
                  ("grain_offset",ctypes.c_uint32),("grain_frames",ctypes.c_uint16)]
    records=(Entry*58).in_dll(lib,"zpcm_catalog")
    cycles=(ctypes.c_int16*14848).in_dll(lib,"zpcm_cycles")
    grains=(ctypes.c_int8*92800).in_dll(lib,"zpcm_grains")
    decode=(ctypes.c_int16*256).in_dll(lib,"zpcm_decode")
    lib.zpcm_grain_at.argtypes=[ctypes.c_uint,ctypes.c_uint]
    lib.zpcm_grain_at.restype=ctypes.c_int16
    lib.zpcm_cycle_at.argtypes=[ctypes.c_uint,ctypes.c_uint]
    lib.zpcm_cycle_at.restype=ctypes.c_int16
    ids=set()
    out=[]
    for i,rec in enumerate(records):
        ident=rec.id.decode("ascii")
        assert ident not in ids
        ids.add(ident)
        cycle=list(cycles[rec.cycle_offset:rec.cycle_offset+256])
        codes=list(grains[rec.grain_offset:rec.grain_offset+rec.grain_frames])
        grain=[decode[128+v] for v in codes]
        assert cycle==[lib.zpcm_cycle_at(i,p) for p in range(256)]
        assert grain==[lib.zpcm_grain_at(i,p) for p in range(rec.grain_frames)]
        out.append((ident,cycle,grain,struct.pack("<"+"b"*len(codes),*codes)))
    assert all("w"+str(i) in ids for i in range(20))
    return out, {"c_sha256":hashlib.sha256(c.read_bytes()).hexdigest(),
                 "h_sha256":hashlib.sha256(header.read_bytes()).hexdigest()}

def timing(call, rounds):
    measure=[]
    for _ in range(rounds):
        start=time.perf_counter_ns()
        call()
        measure.append((time.perf_counter_ns()-start)/1000)
    return statistics.median(measure)

def user_samples(rate):
    # Synthetic test material only; exactly six seconds across ten slots.
    durations=[1.8,.9,.6,.3,.5,.5,.4,.4,.3,.3]
    rng=random.Random(492)
    for i,dur in enumerate(durations):
        n=round(rate*dur)
        values=[]
        for j in range(n):
            t=j/rate
            mode=i%5
            if mode==0: v=.70*math.sin(2*math.pi*(110+30*t)*t)
            elif mode==1: v=.55*math.sin(2*math.pi*220*t)+.18*math.sin(2*math.pi*660*t)
            elif mode==2: v=.6*rng.uniform(-1,1)*math.exp(-t*12)
            elif mode==3: v=.5*(1 if math.sin(2*math.pi*75*t)>0 else -1)
            else: v=.7*math.sin(2*math.pi*90*t)*math.exp(-t*8)
            values.append(round(v*32767))
        yield f"U{i+1:02d}",values
def run(args):
    with tempfile.TemporaryDirectory() as tmp:
        bank,provenance=load_bank(args.bank,pathlib.Path(tmp))
    rows=[]
    def check(group,ident,values,stored):
        pcm=pack16(values)
        base=stored if stored is not None else pcm
        codec,loss=encode_lossless(base, delta=stored is None)
        assert decode_lossless(codec,loss)==base
        adpcm=encode_adpcm(values)
        restored=decode_adpcm(adpcm,len(values))
        assert len(restored)==len(pcm)
        assert restored==decode_adpcm(adpcm,len(values))
        sn,rmse,peak=snr(values,unpack16(restored))
        row=dict(group=group,id=ident,frames=len(values),pcm16_bytes=len(pcm),
                 v1_or_raw_bytes=len(base),lossless_bytes=len(loss),lossless_codec=codec,
                 adpcm_bytes=len(adpcm),snr_db=sn,rmse_lsb=rmse,peak_error_lsb=peak,
                 lossless_decode_us_host=timing(lambda:decode_lossless(codec,loss),30),
                 adpcm_decode_us_host=timing(lambda:decode_adpcm(adpcm,len(values)),30))
        rows.append(row)
    for ident,cycle,grain,codes in bank:
        check("cycle",ident,cycle,None)
        check("grain",ident,grain,codes)
        # Exact restoration of the stored companded codes is the lossless reference.
    for rate in (24000,48000):
        for ident,values in user_samples(rate):
            check(f"user_{rate}",ident,values,None)
    # Regression edge cases: odd lengths and exact frame count / sentinel predictor.
    for n in (1,2,3,255,256,257,511,512,513):
        v=[-32768 if i%2 else 32767 for i in range(n)]
        out=unpack16(decode_adpcm(encode_adpcm(v),n))
        assert len(out)==n and all(out[i]==v[i] for i in range(0,n,BLOCK))
    summary={}
    for group in sorted({r["group"] for r in rows}):
        rr=[r for r in rows if r["group"]==group]
        summ={f:sum(r[f] for r in rr) for f in ("frames","pcm16_bytes","v1_or_raw_bytes","lossless_bytes","adpcm_bytes")}
        # each asset needs its own tag, frame count and payload length (9 B illustrative)
        summ["assets"]=len(rr)
        summ["illustrative_index_bytes"]=9*len(rr)
        s=[r["snr_db"] for r in rr if r["snr_db"] is not None]
        summ.update(snr_median_db=statistics.median(s),snr_min_db=min(s),
                    adpcm_decode_median_us_host=statistics.median(r["adpcm_decode_us_host"] for r in rr),
                    adpcm_decode_max_median_us_host=max(r["adpcm_decode_us_host"] for r in rr),
                    lossless_decode_median_us_host=statistics.median(r["lossless_decode_us_host"] for r in rr),
                    worst_snr_id=min((r for r in rr if r["snr_db"] is not None),key=lambda r:r["snr_db"])["id"])
        summary[group]=summ
    args.out.mkdir(parents=True,exist_ok=True)
    with (args.out/"results.csv").open("w",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=rows[0].keys());writer.writeheader();writer.writerows(rows)
    result=dict(provenance=provenance,host="Python 3.12/audioop; host wall time, not FM-1",
                caveat="grain comparison uses PCM16 decoded from the v1 companded source, not master files; no listening validation",
                groups=summary,assertions="PASS: 58 IDs incl. w0-w19, original readers, lossless bit exact, ADPCM length+determinism+edge cases")
    (args.out/"summary.json").write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps(result,indent=2))

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--bank",type=pathlib.Path,default=pathlib.Path(__file__).parent.parent/"pcm-compact")
    p.add_argument("--out",type=pathlib.Path,default=pathlib.Path(__file__).parent)
    run(p.parse_args())

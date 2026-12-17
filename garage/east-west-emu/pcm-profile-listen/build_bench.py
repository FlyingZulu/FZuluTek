#!/usr/bin/env python3
"""Zulu Garage: candidate storage profiles and reversible listening coloration.
Reference is an original 6 s test phrase using two compact-v1 cycles and
procedural test drums; NOT a render of the production EAST/WEST DSP.
Run: python build_bench.py --bank ../pcm-compact --out ./dist
"""
import argparse
import hashlib
import json
import pathlib
import re
import struct
import wave
import time

import numpy as np
from scipy import signal

SR=48000
BPM=160
N=6*SR
EXPECTED_BLOB="e170af4ca545ff0639c55be16d73e219a16e66d6"
PROFILES={
    "normal":{"label":"NORMAL","rate":48000,"codec":"pcm16","tone":None},
    "eco":{"label":"ECO","rate":32000,"codec":"mu8","tone":{"cutoff":8000,"blend":0.19,"drive":1.25,"ratio":1.5,"threshold":-16.0,"attack_ms":12,"release_ms":115}},
    "lofi":{"label":"LO-FI","rate":16000,"codec":"mu8","tone":{"cutoff":4200,"blend":0.27,"drive":1.9,"ratio":2.0,"threshold":-17.0,"attack_ms":9,"release_ms":105}},
}
def sha(data): return hashlib.sha256(data).hexdigest()
def load_cycles(path):
    data=(path/"zulu_pcm.c").read_bytes()
    blob=hashlib.sha1(b"blob "+str(len(data)).encode()+b"\0"+data).hexdigest()
    if blob!=EXPECTED_BLOB: raise ValueError(f"Bank blob changed: {blob}; do not silently substitute.")
    text=data.decode()
    match=re.search(r"zpcm_cycles\[14848\]\s*=\s*\{(.*?)\};",text,re.S)
    cycles=np.array([int(n) for n in re.findall(r"-?\d+",match.group(1))],dtype=np.float64).reshape(58,256)
    cat=dict((ident,int(offset)//256) for ident,offset in re.findall(r'\{"([^"]+)",(\d+)u,\d+u,\d+u\}',text))
    assert len(cat)==58
    out=[]
    for ident in ("w13","w8"):
        c=cycles[cat[ident]]/32768
        c-=c.mean()
        c/=max(np.max(np.abs(c)),1e-8)
        out.append(c)
    return out,{"git_blob":blob,"c_sha256":sha(data),"ids":["w13","w8"]}
def env(t,atk,rel,hold=None):
    if hold is None: hold=t[-1]
    return np.minimum(t/atk,1)*np.clip((hold-t)/rel,0,1)
def osc(cycle,hz,t):
    # Band-limit the cycle at the selected pitch; no added production DSP.
    f=np.fft.rfft(cycle)
    f[int(min(len(f)-1,(SR*.45)//hz))+1:]=0
    b=np.fft.irfft(f,n=256)
    phase=hz*t*256
    k=phase.astype(np.int64)
    frac=phase-k
    return b[k%256]*(1-frac)+b[(k+1)%256]*frac
def make_take(cycles):
    rng=np.random.default_rng(95217)
    bass,organ=cycles
    out=np.zeros(N,np.float64)
    step=SR*60/BPM/4
    def add(i,tone,amp):
        start=int(round(i*step));end=min(N,start+len(tone))
        if end>start: out[start:end]+=amp*tone[:end-start]
    def tim(d):return np.arange(int(SR*d))/SR
    # kick, deterministic bandpassed snare, cymbals and short metal-like hits.
    for i in [0,6,10,16,22,26,32,38,42,48,54,58]:
        t=tim(.235); phase=2*np.pi*(49*t+100*.020*(1-np.exp(-t/.020)))
        add(i,np.sin(phase)*np.exp(-t*18)*np.minimum(t/.0015,1),.59)
    for i in [4,12,20,28,36,44,52,60]:
        t=tim(.18); n=rng.standard_normal(len(t))
        n=signal.sosfilt(signal.butter(2,[900,9900],fs=SR,btype="bandpass",output="sos"),n)
        add(i,(.70*n+.28*np.sin(2*np.pi*182*t))*np.exp(-t*23)*np.minimum(t/.0015,1),.20)
    for i in list(range(2,64,4))+[7,15,23,31,39,47,55,63]:
        t=tim(.066 if i%4==2 else .035); n=rng.standard_normal(len(t))
        n=signal.sosfilt(signal.butter(2,6100,fs=SR,btype="highpass",output="sos"),n)
        add(i,n*np.exp(-t*43)*np.minimum(t/.0007,1),.13 if i%4==2 else .08)
    for bar,root in enumerate([55,55,65.406,49]):
        for i,ratio in [(0,1),(3,1),(8,1.5),(11,1),(14,2)]:
            t=tim(.20 if i in (0,8) else .13)
            b=.70*osc(bass,root*ratio,t)+.30*np.sin(2*np.pi*root*ratio*t)
            add(16*bar+i,b*env(t,.005,.045),.28)
        for i in [2,10]:
            t=tim(.32); freqs=[root*4,root*4*2**(3/12),root*4*2**(7/12)]
            chord=sum(osc(organ,hz,t) for hz in freqs)/len(freqs)
            add(16*bar+i,chord*env(t,.012,.09),.19)
    for i in [15,31,47,61]:
        t=tim(.17)
        metal=(np.sin(2*np.pi*1397*t)+.43*np.sin(2*np.pi*2523*t)+.24*np.sin(2*np.pi*5710*t))
        add(i,metal*np.exp(-t*19)*np.minimum(t/.002,1),.085)
    out-=out.mean()
    # Very short boundary fades, same reference for each version.
    n=192;out[:n]*=np.linspace(0,1,n);out[-n:]*=np.linspace(1,0,n)
    out*=.82/np.max(np.abs(out))
    return np.round(out*32767).astype("<i2")
def convert_rate(x, rate_in, rate_out):
    if rate_in==rate_out: return x.copy()
    from math import gcd
    g=gcd(rate_in,rate_out)
    return signal.resample_poly(x,rate_out//g,rate_in//g,window=("kaiser",8.6),padtype="constant")
def encode(raw,codec,rate):
    if codec=="pcm16":
        payload=np.clip(np.round(raw*32768),-32768,32767).astype("<i2").tobytes()
        codec_id=0
    elif codec=="mu8":
        q=np.sign(raw)*np.log1p(255*np.minimum(np.abs(raw),1))/np.log1p(255)
        payload=np.round(q*127).astype(np.int8).tobytes()
        codec_id=1
    else: raise ValueError(codec)
    return struct.pack("<4sB3xII",b"ZPCM",codec_id,rate,len(raw))+payload
def decode(blob):
    magic,codec_id,rate,frames=struct.unpack_from("<4sB3xII",blob)
    assert magic==b"ZPCM"
    payload=blob[16:]
    if codec_id==0:
        q=np.frombuffer(payload,dtype="<i2").astype(np.float64)/32768
    elif codec_id==1:
        q=np.frombuffer(payload,dtype=np.int8).astype(np.float64)/127
        q=np.sign(q)*np.expm1(np.abs(q)*np.log1p(255))/255
    else: raise ValueError(codec_id)
    assert q.size==frames
    return q,rate
def colour(x,p):
    lp=signal.sosfilt(signal.butter(1,p["cutoff"],fs=SR,output="sos"),x)
    y=(1-p["blend"])*x+p["blend"]*lp
    y=np.tanh(y*p["drive"])/p["drive"]
    # Causal no-lookahead envelope, intended as a cheap style candidate, not an MCU implementation.
    threshold=10**(p["threshold"]/20)
    a=np.exp(-1/(SR*p["attack_ms"]/1000));r=np.exp(-1/(SR*p["release_ms"]/1000))
    val=0.
    gain=np.empty_like(y)
    for i,sample in enumerate(abs(y)):
        coef=a if sample>val else r
        val=coef*val+(1-coef)*sample
        gain[i]=(threshold/max(val,1e-12))**(1-1/p["ratio"]) if val>threshold else 1
    return y*gain
def pcm16(x):
    assert np.all(np.isfinite(x))
    return np.clip(np.round(x*32768),-32768,32767).astype("<i2")
def write_wav(path,pcm):
    assert pcm.size==N
    with wave.open(str(path),"wb") as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(SR);w.writeframes(pcm.tobytes())
def rms(x):return float(np.sqrt(np.mean(np.square(x))))
def wave_peaks(x):
    return [round(float(np.max(np.abs(a))),3) for a in np.array_split(x,150)]
def main(args):
    cycles,prov=load_cycles(args.bank)
    ref_pcm=make_take(cycles)
    ref=ref_pcm.astype(float)/32768
    out=args.out;out.mkdir(parents=True,exist_ok=True)
    stats={"title":"Zulu Garage — écoute NORMAL / ECO / LO-FI","source":{"duration":6,"rate":SR,"bpm":BPM,"bars":4,"sha256_pcm16":sha(ref_pcm.tobytes()),"description":"Prise de test originale : caisse claire, grosse caisse, hats et note/accord à partir des cycles w13/w8 de la banque compact v1. Pas de rendu moteur EAST/WEST ni une prise utilisateur.", "bank":prov},"profiles":[],"variants":{}}
    base=16+len(ref_pcm)*2
    for key,p in PROFILES.items():
        native=convert_rate(ref,SR,p["rate"])
        assert len(native)==p["rate"]*6
        started=time.perf_counter_ns()
        packed=encode(native,p["codec"],p["rate"])
        enc_ms=(time.perf_counter_ns()-started)/1e6
        times=[]
        for _ in range(20):
            started=time.perf_counter_ns();decoded,rate=decode(packed);times.append((time.perf_counter_ns()-started)/1e6)
        reconstructed=convert_rate(decoded,rate,SR)
        assert len(reconstructed)==N and rate==p["rate"]
        p16=pcm16(reconstructed)
        if key=="normal": assert np.array_equal(p16,ref_pcm)
        actual=p16.astype(float)/32768
        err=rms(ref-actual)
        metrics={"id":key,"name":p["label"],"sample_rate":rate,"codec":p["codec"],"payload_bytes":len(packed)-16,"container_bytes":len(packed),"container_sha256":sha(packed),"pcm16_native_bytes":len(decoded)*2,"saving_pct":round((1-len(packed)/base)*100,2),"encode_ms_host":round(enc_ms,3),"decode_median_ms_host":round(float(np.median(times)),3),"snr_db":round(20*np.log10(rms(ref)/err),2) if err else None,"tone":p["tone"],"same_byte_budget_duration_s":round(6*(base-16)/(len(packed)-16),2)}
        # Keep packed data as evidence; browser listens to fixed-rate WAV renders.
        (out/(key+".zpcm")).write_bytes(packed)
        variants={"raw":actual}
        if p["tone"]:variants["tone"]=pcm16(colour(actual,p["tone"])).astype(float)/32768
        for variant,data in variants.items():
            name=f"{key}-{variant}.wav"
            pcm=pcm16(data)
            write_wav(out/name,pcm)
            x=pcm.astype(float)/32768
            assert np.max(np.abs(x))<.99 and rms(x)>.01
            stats["variants"][f"{key}-{variant}"]={"file":name,"rms":rms(x),"peak":float(np.max(np.abs(x))),"peaks":wave_peaks(x),"sha256_wav":sha((out/name).read_bytes())}
        stats["profiles"].append(metrics)
    target=min(v["rms"] for v in stats["variants"].values())
    for v in stats["variants"].values():v["match_gain"]=target/v["rms"]
    stats["note"]="Stockage mesuré dans un format de banc (entête 16 octets), sans index réel, code, buffers FX, RAM de transition ni empreinte moteur. PCM 16 bits natif = buffer décodé intégral théorique. Décodage hôte numpy, pas FM-1. Profil fixe hors paliers automatiques ; amplitudes égalisables par RMS, à confirmer à l'écoute. Lecture WAV 48 kHz, coloration non inscrite dans le stockage."
    (out/"results.json").write_text(json.dumps(stats,ensure_ascii=False,indent=2)+"\n")
    summary={k:v for k,v in stats.items() if k!="variants"}
    summary["variants"]={k:{i:j for i,j in v.items() if i!="peaks"} for k,v in stats["variants"].items()}
    (args.report).write_text(json.dumps(summary,ensure_ascii=False,indent=2)+"\n")
    print(json.dumps(summary,ensure_ascii=False,indent=2))
if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--bank", type=pathlib.Path,default=pathlib.Path(__file__).parent.parent/"pcm-compact")
    parser.add_argument("--out",type=pathlib.Path,default=pathlib.Path("./dist"))
    parser.add_argument("--report",type=pathlib.Path,default=pathlib.Path("./summary.json"))
    main(parser.parse_args())

#!/usr/bin/env python3
import struct,subprocess,pathlib,json,sys
def inspect(elf,ram):
    symbols=subprocess.check_output(['readelf','-sW',str(elf)],text=True)
    data=pathlib.Path(ram).read_bytes(); results={}
    for l in symbols.splitlines():
        t=l.split()
        if len(t)==8 and (t[-1].startswith(('r08_','r09_','r10_','r11_','r12_','r13_')) or t[-1] in ('fm1b_dbg','audio_xruns','audio_cpu_pct','blocks','empty_blocks','wrong','push_fail') ) and t[3]=='OBJECT':
            off=int(t[1],16)-0x1c00000; n=int(t[2])//4
            if n==0: continue
            v=struct.unpack_from('<'+'I'*n,data,off); results[t[-1]]=v[0] if n==1 else v
    return results
def check_hash(n):
    # Precompute period; bytes identical for each cycle, FNV-1a streaming.
    import itertools
    pcm=bytearray()
    for f in range(35072):
        mix=sum((t+1)*1000+((f*17+(f>>8)*29+t*73)%511)-255 for t in range(4))
        pcm.extend(struct.pack('<hh',mix,mix))
    hash=2166136261
    for b in itertools.islice(itertools.cycle(pcm),n):
        hash=((hash^b)*16777619)&0xffffffff
    return hash
if __name__=='__main__':
    elf,ram=sys.argv[1:3]; s=inspect(elf,ram)
    if 'r09_drained' in s:
        expected=check_hash(s['r09_drained']); s['hash_expected']=expected;s['hash_exact']=expected==s['r09_hash']
        s['bytes_pending']=s['blocks']*1024-s['r09_drained']
    print(json.dumps(s,sort_keys=True))
    if 'r09_drained' in s:
        assert s['hash_exact'] and 0<=s['bytes_pending']<=4096 and not any(s[k] for k in ('audio_xruns','empty_blocks','wrong','push_fail','r08_badfx','r08_badowner','r08_over','r09_whole_over'))
        assert s['fm1b_dbg'][5]==0 and s['r08_count']>0
        assert s['r13_errors']==0 and s['r13_off']>0

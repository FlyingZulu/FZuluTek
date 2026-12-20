#!/usr/bin/env python3
"""Read untouched RAM dump and require exact oracle on each SRC prefix.
Report all negatives; never convert a prefix match into an admission."""
import json,re,struct,subprocess,pathlib,sys
def inspect(p,oracle):
    elf=p/'witness/build/boosttest.elf'
    ram=(p/'ram.bin').read_bytes()
    s=json.loads((p/'verify.json').read_text())
    for line in subprocess.check_output(['readelf','-sW',str(elf)],text=True).splitlines():
        t=line.split()
        if len(t)==8 and t[3]=='OBJECT' and t[-1].startswith('r14_'):
            v=struct.unpack_from('<'+'I'*(int(t[2])//4),ram,int(t[1],16)-0x1c00000)
            s[t[-1]]=v if len(v)>1 else v[0]
    b=json.loads((p/'bench.json').read_text())
    s['starvedHalves']=b['starvedHalves'];s['audioFrames']=b['audioFrames'];s['emulatedMs']=b['emulatedMs']
    s['ram_sections']=[int(v) for v in re.search(r'RAM code .ram_text (\d+) B of \d+; RAM .data\+\.bss (\d+) B of \d+; pool (\d+) B', (p/'build.log').read_text()).groups()]
    s['ram_total']=sum(s['ram_sections'])
    if 'r14_used' in s:
        consumed=subprocess.check_output([oracle,str(s['r14_used'])],text=True).split()
        produced=subprocess.check_output([oracle,str(s['r14_made'])],text=True).split()
        s['src_prefix_exact']=int(consumed[3])==s['r14_src_hash']
        s['src_input_count_exact']=int(produced[0])==s['r14_src_in'] and int(produced[2])==s['r14_src_clips']
        s['queue_pending']=s['r14_made']-s['r14_used']
        s['complete_src']=s['r14_used']==s['r08_count']*256 and not s['r14_under'] and not s['r14_bad'] and not s['r14_sticky']
    elif 'r13_src_out' in s:
        consumed=subprocess.check_output([oracle,str(s['r13_src_out'])],text=True).split()
        s['src_prefix_exact']=int(consumed[3])==s['r13_src_hash']
        s['src_input_count_exact']=int(consumed[0])==s['r13_src_in'] and int(consumed[2])==s['r13_src_clips']
    s['storage_exact_complete']=bool(s['hash_exact'] and 0<=s['bytes_pending']<=4096 and not any(s[k] for k in ('audio_xruns','starvedHalves','empty_blocks','wrong','push_fail','r08_badfx','r08_over','r09_whole_over','r12_critical','r12_invalid','r13_errors')))
    s['admissible_diagnostic']=bool(s['storage_exact_complete'] and not s['r08_badowner'] and (s.get('complete_src',True)) and s.get('src_prefix_exact',True) and s.get('src_input_count_exact',True))
    return s
if __name__=='__main__':
    root=pathlib.Path(sys.argv[1]);oracle=sys.argv[2];result={}
    for p in sorted(root.glob('*')):
        if (p/'verify.json').exists() and (p/'bench.json').exists():result[p.name]=inspect(p,oracle)
    print(json.dumps(result,sort_keys=True,indent=2))

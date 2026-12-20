"""Re-read raw native evidence with the pinned R14 oracle and guard.
Reject vacuous boot-only snapshots. Never admit a master or product."""
import csv,importlib.util,json,pathlib,re,struct,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parent.parent; I=ROOT/'boost-r15-input'; out=pathlib.Path(__file__).parent
rp=ROOT/'boost-r14-west-queue/inspect.py'
spec=importlib.util.spec_from_file_location('r14inspect',rp); m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
matrix={}; native_logs=[]; cases=[]
for p in sorted((I/'runs').iterdir()):
    build=p/'build.log'
    if not build.exists():continue
    native_logs.append(f'==== {p.name} ====\n'+build.read_text()+'\n')
    w=p/'witness'; b=w/'east/bridge.c'; a=w/'app.c'; t=w/'fm1.toml'
    if not (p/'verify.json').exists():
        matrix[p.name]={'admissible_diagnostic':False,'status':'BUILD_REJECTED'};continue
    s=m.inspect(p,str(I/'master-oracle/oracle') if p.name.startswith('musical') else str(ROOT/'boost-r14-input/oracle'))
    s['status']='NATIVE_REJECTED';s['source']='R30-master-excerpts' if p.name.startswith('musical') else 'synthetic'
    s['admissible_diagnostic']=bool(s['admissible_diagnostic'] and s['r08_count']>0 and s['emulatedMs']>=1000)
    if not s['r08_count']:s['status']='BOOT_ONLY_INVALID'
    elif s['admissible_diagnostic']:s['status']='DIAGNOSTIC_PASS_NOT_PRODUCT'
    ram=(p/'ram.bin').read_bytes()
    for line in subprocess.check_output(['readelf','-sW',str(w/'build/boosttest.elf')],text=True).splitlines():
        v=line.split()
        if len(v)==8 and v[3]=='OBJECT' and v[-1].startswith('r15_') and int(v[2])%4==0:
            try: vals=struct.unpack_from('<'+'I'*(int(v[2])//4),ram,int(v[1],16)-0x1c00000)
            except struct.error:continue
            if vals:s[v[-1]]=vals[0] if len(vals)==1 else list(vals)
    matrix[p.name]=s
    cfg=t.read_text(); app=a.read_text();bridge=b.read_text()
    cap=lambda name:re.search('-DR14_'+name+r'=(\d+)',cfg).group(1)
    sched=re.findall(r'for\(unsigned i=0;i<(\d+)u;i\+\+\)\{\n  unsigned depth',app)
    native_logs.append((p/'jit.log').read_text()+'\n'+(p/'bench.json').read_text()+'\n'+(p/'verify.json').read_text()+'\n')
    cases.append(dict(case=p.name,fast=cap('FAST'),cap=cap('CAP'),target=cap('TARGET'),quantum=cap('QUANTUM'),limit=cap('LIMIT'),stall=re.search(r'#define R11_STALL (\d+)u',app).group(1),phase=re.search(r'phase>=(\d+)u',app).group(1),ms=s['emulatedMs'],sdk='coop' if 'r15_retry_begin_count' in s else 'probe' if 'r15_usb_max' in s else 'ref',trace='r15_trace' in s,hot='r15_mix4(render_pcm' in app,ramfir='PLAT_RAM_CODE' in (w/'east/cadence_fast.c').read_text(),master=p.name.startswith('musical'),scheduler=' '.join(line.strip() for line in app.splitlines() if 'r11_service();' in line and ('r14_service' in line or 'r15_depth' in line)) if not sched else 'bounded '+sched[0],warm='r09_draws<6u' in app))
(out/'matrix.json').write_text(json.dumps(matrix,sort_keys=True,indent=2)+'\n')
cols=['case','status','source','emulatedMs','r08_count','audio_cpu_pct','r08_peak','r08_ownerpeak','r08_fxpeak','audio_xruns','starvedHalves','r14_min','r14_under','r14_bad','r14_sticky','r14_used','r14_made','r14_src_in','src_prefix_exact','src_input_count_exact','complete_src','empty_blocks','wrong','push_fail','hash_exact','bytes_pending','r12_critical','r09_draws','r09_gap','r15_usb_max','r15_retry_begin_count','r15_retry_attach_count','r15_retry_cancel_count','r15_retry_min_ticks','r15_retry_max_ticks','ram_total','admissible_diagnostic']
with (out/'matrix.csv').open('w') as f:
    writer=csv.DictWriter(f,cols,extrasaction='ignore');writer.writeheader()
    for k,v in matrix.items():writer.writerow({'case':k,**v})
with (out/'CASES.tsv').open('w') as f:
    writer=csv.DictWriter(f,list(cases[0]),delimiter='\t');writer.writeheader();writer.writerows(cases)
(out/'NATIVE-LOGS.txt').write_text('\n'.join(native_logs))
good=[v for v in matrix.values() if v['status']=='NATIVE_REJECTED' and v['r08_count']]
assert all(v['src_prefix_exact'] and v['src_input_count_exact'] for v in good), 'Oracle mismatch'
assert all(not v['audio_xruns'] and not v['starvedHalves'] for v in good)
assert all(not v['admissible_diagnostic'] for v in matrix.values())
print('Native nonempty:',len(good),'emulated ms:',sum(v['emulatedMs'] for v in good),'exact SRC words:',sum(v['r14_used'] for v in good),'build rejects:',sum(v['status']=='BUILD_REJECTED' for v in matrix.values()),'boot-only invalid:',sum(v['status']=='BOOT_ONLY_INVALID' for v in matrix.values()),'admitted:',sum(v['admissible_diagnostic'] for v in matrix.values()))
for k in ['usb-probe','usb-coop-ref','musical-mac12','coop-alt2','coop-mac12-2']:
    if k in matrix:
        v=matrix[k];print(k,{i:v.get(i) for i in cols[3:]})

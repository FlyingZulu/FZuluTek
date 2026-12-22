"""Audit R42 diagnostic runs saved as proofs/<name>/read.json.
Preserve failed rows. No product qualification even when all gates pass."""
import csv,json,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
proofs=Path(sys.argv[1]) if len(sys.argv)>1 else HERE/'proofs'
def read(p):return json.loads(p.read_text())
hashes='r09_hash r32_hash r13_audiohash r13_dryhash r13_poshash r14_src_hash r37_hash r37_state_hash r14_src_in r14_src_clips'.split()
zero='empty_blocks wrong push_fail r08_badowner r08_badfx r08_over r09_whole_over r12_warn r12_critical r12_invalid r13_errors r14_under r14_bad r14_sticky r31_ctrl_fail r32_guard r34_late r34_refused r34_quarantine r37_error r37_refused r37_late r37_quarantine r37_replays starvedHalves'.split()
metrics='r12_warn r12_minframes r09_whole_peak r09_feed_peak r14_min r14_peak r09_gap r09_draws r31_ctrl_accepted ram_total r32_stack lock_max r09_drained r14_used'.split()
def case(name):
    if name.endswith('-jit'):name=name[:-4]
    if name.endswith('long-p900'):return 'new-long-p900'
    if name.endswith('long-p2100'):return 'long-bounded2048-p2100-strict'
    if name.endswith('long-180'):return 'long-bounded2048-180-strict'
    if name.endswith('180-p900'):return 'bounded2048-s2-180-p900'
    return 'bounded2048-s2-'+name.split('-')[-1]
w=csv.writer(sys.stdout);w.writerow(['name','case','n','verdict','failures']+metrics)
for p in sorted(proofs.iterdir()):
    if not p.is_dir() or not (p/'read.json').exists():continue
    name=p.name;d=read(p/'read.json');n=d.get('r08_count',0);c=case(name)
    ref=read(HERE/'reference'/('reference-r38-long-jit.json' if 'long' in name else 'reference-r37-jit.json'))
    baseline=read(proofs/'r40-new-long-p900'/'read.json') if c=='new-long-p900' and (proofs/'r40-new-long-p900'/'read.json').exists() else None
    if c!='new-long-p900':baseline=read(HERE/'reference'/f'{c}.json')
    errors=[]
    for k in hashes:
        if not (k in d and d[k]==ref.get(k) and (baseline is None or d[k]==baseline.get(k))):errors.append('identity:'+k)
    for k in zero:
        if d.get(k)!=0:errors.append(k)
    expect=10240 if 'long' in name else 1800
    for k,v in {'r08_count':expect,'r09_drained':expect*1024,'r14_used':expect*256,'r37_samples':expect*279,'r37_blocks':expect,'r37_jobs':expect,'r32_jobs':expect,'r32_ok':expect,'r32_finished':1}.items():
        if d.get(k)!=v:errors.append('accounting:'+k)
    if d.get('r09_whole_peak',139264)>=139264:errors.append('deadline')
    if d.get('r14_min',0)<256:errors.append('src_min')
    if d.get('r14_made',-1)-d.get('r14_used',0) not in range(2049):errors.append('src_accounting')
    if d.get('r12_minframes',0)<=2205:errors.append('reserve')
    if baseline and not name.endswith('-jit') and not name.startswith('trace'):
        if d.get('ram_total',2**32-1)>baseline['ram_total']:errors.append('ram_vs_R40')
        if d.get('r12_minframes',0)<baseline['r12_minframes']:errors.append('reserve_vs_R40')
        if d.get('r09_whole_peak',139264)>baseline['r09_whole_peak']:errors.append('peak_vs_R40')
        if d.get('r09_draws',0)<baseline['r09_draws']:errors.append('lcd_count_vs_R40')
        if d.get('r31_ctrl_accepted',0)<baseline['r31_ctrl_accepted']:errors.append('poll_count_vs_R40')
    if 'long' in name and not name.endswith('-jit'):
        j=proofs/(name+'-jit')
        if not (j/'read.json').exists():errors.append('missing_jit_pair')
        else:
            dj=read(j/'read.json')
            for k in hashes+['elf_sha256']:
                if k not in dj or dj[k]!=d.get(k):errors.append('jit_identity:'+k)
            for k in zero:
                if dj.get(k)!=0:errors.append('jit_nonzero:'+k)
            if (p/'build.sha256').read_bytes()!=(j/'build.sha256').read_bytes():errors.append('jit_binary')
    status='TRACE_ONLY' if name.startswith('trace') else 'REFUS' if errors else 'PASS_DIAGNOSTIC'
    w.writerow([name,c,n,status,';'.join(errors)]+[d.get(k,'MISSING') for k in metrics])

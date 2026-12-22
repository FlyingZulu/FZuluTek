"""Candidate-only diagnostic audit. Never treat trace as a timing candidate."""
import json,sys
from pathlib import Path
from prepare import HERE
case,mode,folder=sys.argv[1:4];p=Path(folder)
if mode not in ('snapshot','rearm'): raise SystemExit('TRACE NOT QUALIFICATION')
baseline=json.loads((HERE/'reference'/f'{case}.json').read_text())
n=baseline['r08_count']
ref=json.loads((HERE/'reference'/('reference-r38-long-jit.json' if n==10240 else 'reference-r37-jit.json')).read_text())
keys='r09_hash r32_hash r13_audiohash r13_dryhash r13_poshash r14_src_hash r37_hash r37_state_hash r14_src_in r14_src_clips'.split()
zero='empty_blocks wrong push_fail r08_badowner r08_badfx r08_over r09_whole_over r12_warn r12_critical r12_invalid r13_errors r14_under r14_bad r14_sticky r31_ctrl_fail r32_guard r34_late r34_refused r34_quarantine r37_error r37_refused r37_late r37_quarantine r37_replays starvedHalves'.split()
d=json.loads((p/'read.json').read_text());errors=[]
def require(ok,tag):
    if not ok:errors.append(tag)
for k in keys: require(k in d and d[k]==ref.get(k)==baseline.get(k),'identity:'+k)
for k in zero:require(d.get(k)==0,'nonzero:'+k)
for k,v in {'r08_count':n,'r09_drained':n*1024,'r14_used':n*256,'r37_samples':n*279,'r37_blocks':n,'r37_jobs':n,'r32_jobs':n,'r32_ok':n,'r32_finished':1}.items():
    require(d.get(k)==v,'accounting:'+k)
require(d.get('r09_whole_peak',139264)<139264,'deadline')
require(d.get('r14_made',-1)-d.get('r14_used',0) in range(2049),'src_accounting')
require(d.get('r14_min',0)>=256,'src_min')
require(d.get('r12_minframes',0)>2205,'reserve')
require(d.get('r12_minframes',0)>=baseline['r12_minframes'],'reserve_vs_R40')
require(d.get('ram_total',2**32-1)<=baseline['ram_total'],'ram_vs_R40')
if n==10240:
    j=Path(str(p)+'-jit')
    if not (j/'read.json').exists():errors.append('missing_jit')
    else:
        dj=json.loads((j/'read.json').read_text())
        for k in keys+['elf_sha256']:require(k in dj and dj[k]==d.get(k),'jit:'+k)
        for k in zero:require(dj.get(k)==0,'jit_nonzero:'+k)
        require(dj.get('r12_minframes',0)>2205,'jit_reserve')
        require(dj.get('r09_whole_peak',139264)<139264,'jit_deadline')
        require((p/'build.sha256').read_bytes()==(j/'build.sha256').read_bytes(),'jit_binary')
metrics=['r12_minframes','r09_whole_peak','r14_peak','r09_feed_peak','r09_gap','r09_draws','r31_ctrl_accepted','ram_total','r32_stack','lock_max']
report={k:{'R40':baseline.get(k),'R41':d.get(k)} for k in metrics}
print(json.dumps({'verdict':'REFUS' if errors else 'PASS_DIAGNOSTIC_ONLY','errors':errors,'case':case,'mode':mode,'metrics':report,'unqualified':['CPU0 stack','actual input ACK','physical USB','true WEST0036 MIX WET','SDK full provenance','CPU2 fallback R20','FM-1 physical']},indent=2))
raise SystemExit(bool(errors))

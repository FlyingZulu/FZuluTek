"""Refuse any missing required field or mismatch. Diagnostic only: no owner/USB/wet/board.
For long tests same-binary JIT reference; for 1800 use exact R37 JIT output counters.
UI-poll throughput is reported, not silently turned into a qualification."""
import csv,json,sys
from pathlib import Path
p=Path(sys.argv[1]);short=json.loads(Path(sys.argv[2]).read_text());long=json.loads((p/'long-jit.json').read_text()) if (p/'long-jit.json').exists() else None
hashes='r09_hash r32_hash r13_audiohash r13_dryhash r13_poshash r14_src_hash r37_hash r37_state_hash r14_src_in r14_src_clips'.split()
zero='empty_blocks wrong push_fail r08_badowner r08_badfx r08_over r09_whole_over r12_warn r12_critical r12_invalid r13_errors r14_under r14_bad r14_sticky r31_ctrl_fail r32_guard r34_late r34_refused r34_quarantine r37_error r37_refused r37_late r37_quarantine r37_replays starvedHalves'.split()
report='r09_whole_peak r09_drained r14_used r12_minframes r14_min r12_warn r12_critical empty_blocks wrong push_fail r08_badowner r08_badfx r14_under r09_draws r31_ctrl_accepted ram_total r32_stack'.split()
writer=csv.writer(sys.stdout);writer.writerow(['variant','expected_blocks','verdict','mismatches']+report)
for f in sorted(p.glob('*.json')):
 if f.name=='reference-r37-jit.json':continue
 d=json.loads(f.read_text());n=10240 if f.stem.startswith('long-') else 1800
 ref=long if n==10240 else short
 errors=[]
 if ref is None:errors.append('missing reference')
 else:
  for k in hashes:
   if k not in d or k not in ref or d[k]!=ref[k]:errors.append(k)
 for k in zero:
  if d.get(k)!=0:errors.append(k)
 exp={'r08_count':n,'r09_drained':n*1024,'r14_used':n*256,'r37_samples':n*279,'r37_blocks':n,'r37_jobs':n,'r32_jobs':n,'r32_ok':n,'r32_finished':1}
 for k,v in exp.items():
  if d.get(k)!=v:errors.append(k)
 if d.get('r09_whole_peak',139264)>=139264:errors.append('deadline')
 if d.get('r14_made',-1)-d.get('r14_used',0) not in range(2049):errors.append('src_accounting')
 if d.get('r14_min',0)<256:errors.append('src_min')
 if d.get('r12_minframes',0)<2205:errors.append('reserve')
 # Match guard validity, hashes AND complete counters, not just no xrun.
 writer.writerow([f.stem,n,'REFUS' if errors else 'PASS_DIAGNOSTIC', ';'.join(errors)]+[d.get(x,'MISSING') for x in report])

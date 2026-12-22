"""Audit R39 diagnostic: complete counters, independent R38/R37 references,
same-binary JIT pair for long strict; no product qualification."""
import csv,json,sys
from pathlib import Path
p=Path(sys.argv[1])
short=json.loads((p/'reference-r37-jit.json').read_text())
long=json.loads((p/'reference-r38-long-jit.json').read_text())
hashes='r09_hash r32_hash r13_audiohash r13_dryhash r13_poshash r14_src_hash r37_hash r37_state_hash r14_src_in r14_src_clips'.split()
zero='empty_blocks wrong push_fail r08_badowner r08_badfx r08_over r09_whole_over r12_warn r12_critical r12_invalid r13_errors r14_under r14_bad r14_sticky r31_ctrl_fail r32_guard r34_late r34_refused r34_quarantine r37_error r37_refused r37_late r37_quarantine r37_replays starvedHalves'.split()
report='r09_whole_peak r09_drained r14_used r12_minframes r14_min r12_warn r12_critical r09_draws r32_end_draws r31_ctrl_accepted ram_total r32_stack lock_max r09_gap r10_readmin r10_water r14_consume_peak'.split()
writer=csv.writer(sys.stdout);writer.writerow(['variant','expected_blocks','verdict','mismatches']+report)
for f in sorted(p.glob('*.json')):
 if f.name.startswith('reference-'):continue
 d=json.loads(f.read_text());n=10240 if f.stem.startswith('long-') else 1800
 ref=long if n==10240 else short;errors=[]
 for k in hashes:
  if k not in d or k not in ref or d[k]!=ref[k]:errors.append(k)
 if f.stem.endswith('-strict') and n==10240:
  pair=p/(f.stem.removesuffix('-strict')+'-jit.json')
  if not pair.exists():errors.append('missing_jit_pair')
  else:
   j=json.loads(pair.read_text())
   for k in hashes+['elf_sha256']:
    if k not in j or j[k]!=d.get(k):errors.append('jit_'+k)
   for ext in ('.build.sha256','.app.sha256'):
    a=p/(f.stem+ext); b=p/(pair.stem+ext)
    if not a.exists() or not b.exists() or a.read_bytes()!=b.read_bytes():errors.append('jit_pair_'+ext)

 for k in zero:
  if d.get(k)!=0:errors.append(k)
 exp={'r08_count':n,'r09_drained':n*1024,'r14_used':n*256,'r37_samples':n*279,'r37_blocks':n,'r37_jobs':n,'r32_jobs':n,'r32_ok':n,'r32_finished':1}
 for k,v in exp.items():
  if d.get(k)!=v:errors.append(k)
 if d.get('r09_whole_peak',139264)>=139264:errors.append('deadline')
 if d.get('r14_made',-1)-d.get('r14_used',0) not in range(2049):errors.append('src_accounting')
 if d.get('r14_min',0)<256:errors.append('src_min')
 if d.get('r12_minframes',0)<2205:errors.append('reserve')
 writer.writerow([f.stem,n,'REFUS' if errors else 'PASS_DIAGNOSTIC', ';'.join(errors)]+[d.get(x,'MISSING') for x in report])

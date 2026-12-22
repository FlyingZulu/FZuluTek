"""Audit all fixed-stop joint rows against corresponding base. Never classify as product PASS."""
from pathlib import Path
import sys,json,csv
p=Path(sys.argv[1]);out=Path(sys.argv[2])
D={f.stem:json.loads(f.read_text()) for f in p.glob('*.json')}
fields='r08_count r09_drained r09_hash r13_audiohash r13_dryhash r13_poshash r14_made r14_used r14_src_in r14_src_hash r32_jobs r32_ok r32_hash r32_finished'.split()
zero='r09_whole_over r08_over r08_badowner r08_badfx r14_under r14_bad r14_sticky r14_src_clips r13_errors r31_ctrl_fail empty_blocks wrong push_fail r32_guard r34_late r34_refused r34_quarantine r12_warn r12_critical starvedHalves'.split()
rows=[]
for name,d in sorted(D.items()):
 if 'r08_count' not in d:continue
 mode=name.rsplit('-',1)[-1]
 if name.startswith(('long-','service-')):ref='long-base-'+mode
 elif name.startswith('joint-'):ref='joint-base-279-'+mode
 else:ref='sub-base-279-'+mode
 if ref not in D:continue
 r=D[ref]
 bad=[k for k in fields if k not in r or k not in d or d[k]!=r[k]]
 nonzero=[k for k in zero if d.get(k)!=0]
 if d['r09_drained']!=d['r08_count']*1024:bad+=['REC_LENGTH']
 if d.get('r14_used')!=d['r08_count']*256:bad+=['SRC_LENGTH']
 if 'r37_blocks' in d and d['r37_blocks']!=d['r08_count']:bad+=['MODAL_COUNT']
 if 'r37_error' in d and d['r37_error']!=0:bad+=['MODAL_ERROR']
 rows.append({'test':name,'reference':ref,'diagnostic':'PASS' if not bad and not nonzero else 'REFUS','mismatch':' '.join(bad),'nonzero_or_missing':' '.join(nonzero),'blocks':d['r08_count'],'peak_ticks':d['r09_whole_peak'],'ram_B':d['ram_total'],'REC_B':d['r09_drained'],'SRC_frames':d.get('r14_used'),'warnings':d['r12_warn'],'critical':d['r12_critical'],'empty_blocks':d['empty_blocks'],'starvation':d.get('starvedHalves'),'Modal_hash':d.get('r37_hash'),'Modal_state_hash':d.get('r37_state_hash')})
with out.open('w') as f:w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)

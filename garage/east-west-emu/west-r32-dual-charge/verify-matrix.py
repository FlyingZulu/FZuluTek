import json,pathlib,sys,csv
p=pathlib.Path(sys.argv[1]); cases=('serial','dual','fault','flaky','long-nominal','long-stall900','long-stall1337','oracle')
a={k:json.loads((p/k/'metrics.json').read_text()) for k in cases}
ref=a['oracle']
assert ref['oracle_only'] and ref['r08_count']==10240 and ref['r32_finished']==1
assert len({a[k]['r32_prefix_hash'] for k in cases})==1
for k in ('long-nominal','long-stall900','long-stall1337'):
 s=a[k]
 assert s['admissible_diagnostic'] and s['r32_finished']==1 and s['r32_ok']==s['r32_jobs']==s['r08_count']==10240 and s['r32_fallback']==0 and s['r32_bad']==0 and s['r32_guard']==0
 assert s['r32_hash']==ref['r32_hash'] and s['r14_used']==s['r14_made']==2621440 and s['r14_src_hash']==694287259 and s['src_prefix_exact']
 assert s['r09_drained']==10485760 and s['r09_hash']==484013653 and s['bytes_pending']==0
 assert not any(s[f] for f in ('r12_critical','r12_warn','push_fail','empty_blocks','wrong','audio_xruns','starvedHalves','r14_under','r31_ctrl_fail','r08_badfx','r08_badowner'))
 assert (s['r13_audiohash'],s['r13_dryhash'],s['r13_poshash'])==(2247980948,3004162752,3613590446)
assert a['dual']['admissible_diagnostic'] and a['dual']['r32_ok']==a['dual']['r08_count']
assert not a['serial']['admissible_diagnostic'] and not a['fault']['admissible_diagnostic'] and not a['flaky']['admissible_diagnostic']
assert a['fault']['r32_fallback']==1 and a['fault']['r32_jobs']==97 and a['fault']['r32_ok']==96 and a['fault']['r32_cpu2_on']==0
assert a['flaky']['r32_cpu2_on']==0 and a['flaky']['r32_why']==1 and a['flaky']['r32_bad']>0
print('PASS: independent native serial FX reference hash, 3 full 10240-block cases, 30 MiB exact capture, 7864320 exact Q23 samples; both fault profiles refused.')
cols=['case','admissible_diagnostic','oracle_only','emulatedMs','r08_count','r08_peak','audio_cpu_pct','ram_total','r32_jobs','r32_ok','r32_fallback','r32_guard','r32_bad','r32_why','r32_cpu2_on','r32_hash','r32_prefix_hash','r32_stack','r14_used','r14_under','r14_min','src_prefix_exact','empty_blocks','r12_critical','r12_warn','push_fail','bytes_pending','r09_drained','hash_exact','r09_draws','r32_end_draws','r31_ctrl_accepted','r31_ctrl_fail','audio_xruns','starvedHalves']
if len(sys.argv)>2:
 with open(sys.argv[2],'w') as f:
  w=csv.DictWriter(f,fieldnames=cols,extrasaction='ignore');w.writeheader()
  for k,s in a.items():w.writerow({'case':k,**s})

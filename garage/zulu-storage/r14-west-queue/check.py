#!/usr/bin/env python3
"""Qualification of observed harness only; reject source/PCM failures, not suppress them."""
import json,sys,pathlib
s=json.load(open(sys.argv[1]));here=pathlib.Path(__file__).parent
rows={r.split()[0]:int(r.split()[-1]) for r in (here/'CASES.tsv').read_text().splitlines()[1:] if r.strip()}
assert set(s)==set(rows)-{'ramcode4096'},(set(rows)-set(s),set(s)-set(rows))
for name,v in s.items():
 assert v['audio_xruns']==0 and v['starvedHalves']==0,(name,'interrupt')
 if 'src_prefix_exact' in v:
  assert v['src_prefix_exact'] and v['src_input_count_exact'],(name,'oracle')
 if 'r14_used' in v:
  assert v['queue_pending']>=0 and v['queue_pending']<=v['r14_queue_bytes']//4,(name,'bound')
  if rows[name]==240: assert not v['admissible_diagnostic'],(name,'unexpected 240 pass, inspect')
for name in ('base','drain180','base-360','drain180-360'):
 assert s[name]['admissible_diagnostic'],name
assert s['srcwet']['empty_blocks']>0
assert s['warm4096-360-fault']['r14_under']==1 and s['warm4096-360-fault']['r14_sticky']==1 and not s['warm4096-360-fault']['admissible_diagnostic']
for name in ('warm2048-360-long','warm2048-360-180a','warm3072-360-drain','warm4096-360-drain','warm4096-360-nom'):
 assert s[name]['admissible_diagnostic'],name
base=s['drain180-360']
for name in ('warm3072-360-drain','warm4096-360-drain','warm2048-360-drain'):
 v=s[name]
 if not v['admissible_diagnostic']:continue
 assert v['r14_used']==v['r14_made']==2621440 and v['queue_pending']==0
 assert v['bytes_pending']==0 and v['r09_drained']==10485760
 for k in ('r09_hash','r13_dryhash','r13_audiohash','r13_poshash','r13_off','r13_wet'):
  assert v[k]==base[k],(name,k)
print(f"{len(s)} native runs, all oracle prefixes and memory bounds verified. 240MHz queue not admitted; 360MHz diagnostic only.")
for name in ('warm2048-360-long','warm2048-360-180a','warm2048-360-drain','warm3072-360-drain','warm4096-360-drain'):
 v=s[name];print(name,'PASS' if v['admissible_diagnostic'] else 'REJECT','queue min',v['r14_min'],'underruns',v['r14_under'],'PCM empty',v['empty_blocks'],'pending REC',v['bytes_pending'],'RAM',v['ram_total'])

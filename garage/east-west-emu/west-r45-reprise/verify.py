from pathlib import Path
import csv,subprocess,sys,json
P=Path(__file__).resolve().parent/'proofs'
folder=P/'runs'
matrix=subprocess.check_output([sys.executable,'g/audit-r44.py',str(folder)])
assert matrix==(P/'matrix.csv').read_bytes()
rows=list(csv.DictReader(matrix.decode().splitlines()))
assert len(rows)==11 and rows[0]['verdict']=='REFERENCE_REPLAY'
for r in rows:
    assert not any(x.startswith(('identity:','accounting:')) for x in r['failures'].split(';'))
    print(r['name'],r['verdict'],r['r12_warn'],r['r12_minframes'])
h=(P/'host.txt').read_text().splitlines()
assert len(h)==16
for a,b in zip(h[::2],h[1::2]):assert a.replace(' O2 ',' SAN ')==b and 'cases=20000' in a and 'batches=6561' in a
if '--live' in sys.argv:
    for r in rows:
        mode=r['name'];s=(Path('runs')/mode/'witness/app.c').read_text()
        parent=Path('cases/p900/app.c').read_text()
        if mode!='trace-render-p900':
            assert s[s.index('void app_render('):s.index('void app_panic(')]==parent[parent.index('void app_render('):parent.index('void app_panic(')]
        assert s.count('phase>=900u && phase<900u+R11_STALL')==1
    for script,report in [('decode','windows'),('gap','gap')]:
        assert subprocess.check_output([sys.executable,str(P.parent/(script+'.py'))])==(P/(report+'.csv')).read_bytes()

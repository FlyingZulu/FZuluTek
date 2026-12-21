import pathlib,sys
p=pathlib.Path(sys.argv[1]);o=pathlib.Path(sys.argv[2]);n=int(sys.argv[3])
assert n in (16,32,64,128,279)
s=p.read_text()
a='enum{BLOCK=279, MAXN=279, CASES=10, RUNS=12, FIELDS=20};';assert s.count(a)==1
s=s.replace(a,f'enum{{BLOCK=279, MAXN={n}, CASES=2, RUNS=12, FIELDS=20}};')
s=s.replace('static const unsigned sizes[5]={16,32,64,128,279};',f'static const unsigned sizes[1]={{{n}}};')
assert 'r36_jobs==864&&r36_samples==33480' in s
s=s.replace('r36_jobs==864&&r36_samples==33480',f'r36_jobs=={24*((279+n-1)//n)}&&r36_samples==6696')
offset=0 if len(sys.argv)>4 and sys.argv[4]=="unpaired" else (16,32,64,128,279).index(n)*2
for factor in (11,193,61,23,73):
 s=s.replace(f'ci*{factor}u',f'(ci+{offset}u)*{factor}u')
o.write_text(s)

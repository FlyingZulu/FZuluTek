"""Read native diagnostic app's counters/phase peaks from ELF/RAM."""
import pathlib,struct,subprocess,sys,json,re,hashlib
p=pathlib.Path(sys.argv[1]);raw=(p/'ram.bin').read_bytes();assert len(raw)==1048576
e=p/'witness/build/modalprobe.elf';d=json.loads((p/'bench.json').read_text())
for l in subprocess.check_output(['readelf','-sW',str(e)],text=True).splitlines():
 t=l.split()
 if len(t)==8 and t[3]=='OBJECT' and t[-1].startswith('r36_'):
  o=int(t[1],16)-0x1c00000;n=int(t[2]);assert n%4==0 and 0<=o<=len(raw)-n
  a=list(struct.unpack_from('<'+'I'*(n//4),raw,o));d[t[-1]]=a if n>4 else a[0]
fields='split n driven serial_max dual_max serial_sum dual_sum submit_max own_max wait_max worker_max reduce_max check_max count prep_max serial_callback_inner_max dual_callback_inner_max job_bytes other_probe_workspace_bytes ref_bytes'.split()
a=d.pop('r36_rows');assert len(a) in (40*20,10*20,2*20);d['probe']={40*20:'matrix',10*20:'block279',2*20:'block64'}[len(a)]
d['rows']=[dict(zip(fields,a[i:i+20])) for i in range(0,len(a),20)]
j,n,k={'matrix':(480,28800,2880),'block279':(864,33480,720),'block64':(120,6696,144)}[d['probe']]
d['completed_and_exact']=d.get('r36_done')==1 and d.get('r36_error')==0 and d.get('r36_abort')==0 and d.get('r36_jobs')==j and d.get('r36_samples')==n and d.get('r36_state_checks')==k and all(r['count']==12 for r in d['rows'])
m=re.search(r'RAM code .ram_text (\d+) B of \d+; RAM .data\+\.bss (\d+) B of \d+; pool (\d+) B of',(p/'build.log').read_text());assert m
d['ram_sections']=list(map(int,m.groups()));d['ram_total']=sum(d['ram_sections']);d['elf_sha256']=hashlib.sha256(e.read_bytes()).hexdigest()
print(json.dumps(d,indent=2))

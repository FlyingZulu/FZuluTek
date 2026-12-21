import importlib.util, pathlib, sys, json, struct, subprocess
r,p=map(pathlib.Path,sys.argv[1:3]);s=importlib.util.spec_from_file_location('r14',r/'boost-r14-west-queue/inspect.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m)

if '--oracle' in sys.argv:
 out=json.loads((p/'verify.json').read_text())
 out['admissible_diagnostic']=False
 out['oracle_only']=True
 out['bench']=json.loads((p/'bench.json').read_text())
else: out=m.inspect(p,str(r/'boost-r14-input/oracle'))

ram=(p/'ram.bin').read_bytes()
for line in subprocess.check_output(['readelf','-sW',str(p/'witness/build/boosttest.elf')],text=True).splitlines():
 t=line.split()
 if len(t)==8 and t[3]=='OBJECT' and t[-1].startswith(('r31_ctrl_','r32_')):
  vals=struct.unpack_from('<'+'I'*(int(t[2],10)//4),ram,int(t[1],16)-0x1c00000)
  out[t[-1]]=vals[0] if len(vals)==1 else vals
print(json.dumps(out,indent=2,sort_keys=True))

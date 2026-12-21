import importlib.util, pathlib, sys, json, struct, subprocess
r,p=map(pathlib.Path,sys.argv[1:]);s=importlib.util.spec_from_file_location('r14',r/'boost-r14-west-queue/inspect.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
out=m.inspect(p,str(r/'boost-r14-input/oracle'))
ram=(p/'ram.bin').read_bytes()
for line in subprocess.check_output(['readelf','-sW',str(p/'witness/build/boosttest.elf')],text=True).splitlines():
 t=line.split()
 if len(t)==8 and t[3]=='OBJECT' and t[-1].startswith('r31_ctrl_'):
  out[t[-1]]=struct.unpack_from('<I',ram,int(t[1],16)-0x1c00000)[0]
out['r31_ctrl_ok']=bool(out.get('r31_ctrl_accepted',0)>0 and out.get('r31_ctrl_fail',1)==0 and out.get('r31_ctrl_rejected')==2*out.get('r31_ctrl_accepted',-1))
print(json.dumps(out,indent=2,sort_keys=True))

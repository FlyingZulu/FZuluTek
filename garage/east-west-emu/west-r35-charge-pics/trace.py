"""Decode the six CPU0 wall intervals, not a sum of CPU0+CPU2."""
import pathlib,struct,subprocess,sys,json
p=pathlib.Path(sys.argv[1]);raw=(p/'ram.bin').read_bytes();assert len(raw)==1048576
elf=p/'witness/build/boosttest.elf';symbols={}
for l in subprocess.check_output(['readelf','-sW',str(elf)],text=True).splitlines():
 t=l.split()
 if len(t)==8 and t[3]=='OBJECT' and t[-1].startswith('r35_'):
  o=int(t[1],16)-0x1c00000;n=int(t[2]);assert 0<=o<=len(raw)-n and n%4==0
  symbols[t[-1]]=struct.unpack_from('<'+'I'*(n//4),raw,o)
phases=['DRY reader/mix/REC + margin','CPU2 submission','EAST/FLY inclusive','SRC consumption','join/check/FX diagnostic hash','final callback bookkeeping']
data={'phase_labels':phases}
for key in ('first','max','activation','steady'):
 b,t,*v=symbols['r35_'+key];assert len(v)==7 and sum(v[:6])==t
 data[key]={'block':b,'ticks':t,'us':t/24,'phase_ticks':dict(zip(phases,v[:6])),'phase_us':dict(zip(phases,[x/24 for x in v[:6]])),'reserve_frames':v[6]}
data['individual_phase_max_ticks']=dict(zip(phases,symbols['r35_phase_max']))
data['individual_phase_max_block']=dict(zip(phases,symbols['r35_phase_at']))
data['whole_including_trace_bookkeeping_peak_ticks']=symbols['r35_final_peak'][0]
print(json.dumps(data,indent=2))

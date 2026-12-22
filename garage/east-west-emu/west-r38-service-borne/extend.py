"""Fresh diagnostic copy with test duration/blackout parameters only."""
from pathlib import Path
import shutil,sys
base,dst=map(Path,sys.argv[1:3])
stop,phase,stall=map(int,sys.argv[3:6]);assert 0<stop<=10240 and 0<=phase<3000 and 0<stall<=3000-phase
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
p=dst/'app.c';s=p.read_text()
for a,b in [('r08_count>=1800u',f'r08_count>={stop}u'),('phase>=900u && phase<900u+R11_STALL',f'phase>={phase}u && phase<{phase}u+R11_STALL'),('#define R11_STALL 180u',f'#define R11_STALL {stall}u')]:
 assert s.count(a)==1,a;s=s.replace(a,b)
p.write_text(s)

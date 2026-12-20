from pathlib import Path
import shutil,sys
root=Path(sys.argv[1]); donors=Path(sys.argv[2]); fast,quant,cap,target,limit,fault=map(int,sys.argv[3:9]); here=Path(__file__).parent; extra=int(sys.argv[9]) if len(sys.argv)>9 else 0
for f in ('bridge.h','bridge.c','queue.h','cadence_fast.h','cadence_fast.c'):
 src=here/f
 if fast<2 and f in ('bridge.h','bridge.c','cadence_fast.c'):src=here/(f.split('.')[0]+'-v1.'+f.split('.')[1])
 if fast==2 and f=='cadence_fast.c':src=here/'cadence_fast-v2.c'
 if fast==5 and f=='cadence_fast.c':src=here/'cadence_mac.c'
 shutil.copyfile(src,root/'east'/f)
for f in ('cadence.c','cadence.h','cadence_table.h'):shutil.copyfile(donors/f,root/'east'/f)
# Only link the selected cadence to avoid accidental extra table.
if fast:(root/'east'/'cadence.c').unlink()
else:(root/'east'/'cadence_fast.c').unlink()
p=root/'fm1.toml';s=p.read_text();s=s.replace('o2_cflags = [',f'o2_cflags = ["-DR14_FAST={fast}","-DR14_CAP={cap}","-DR14_TARGET={target}","-DR14_QUANTUM={quant}","-DR14_LIMIT={limit}","-DR14_FAULT={fault}",');p.write_text(s)
p=root/'app.c';s=p.read_text()
def repl(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a));s=s.replace(a,b)
repl('#include "east/bench.h"','#include "east/bench.h"\n#include "east/bridge.h"')
repl('r09_ready=1;','r14_init();r09_ready=1;')
repl('if(!za_load(&running)){stage=W_ACTIVE;za_store(&running,1);}\n        r11_service();','if(!za_load(&running)){r14_service();if(!r14_ready())return;stage=W_ACTIVE;za_store(&running,1);}\n        r11_service();r14_service();')
repl('if(R11_SLICE<16)r11_service();','if(R11_SLICE<16){r11_service();r14_service();}')
repl('a=plat_ticks24();if(!r09_east_render(n))r08_badowner++;','a=plat_ticks24();if(!r09_east_render(n))r08_badowner++;\n    if(!r14_consume(n))r08_badowner++;')
if fast>=2 and extra:
 assert extra in (1,2)
 assert s.count('r11_service();r14_service();')==2
 s=s.replace('r11_service();r14_service();','r11_service();if(r14_service()){'+('r11_service();'*extra)+'}')
if limit:
 assert limit%256==0
 repl('if(!za_load(&running)||n>APP_BLOCK)return;','if(!za_load(&running)||n>APP_BLOCK)return;\n    if(za_load(&blocks)>='+str(limit//256)+'u)return;')
p.write_text(s)

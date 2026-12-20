"""Only patch a disposable R14 witness; no engine or SDK change."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);mode=int(sys.argv[2]); steps=int(sys.argv[3]); budget=int(sys.argv[4])
a=p/'app.c';s=a.read_text()
def repl(x,y):
 global s
 assert s.count(x)==1,(x,s.count(x))
 s=s.replace(x,y)
# Expose approximate headroom in mono output frames, without disturbing queue cursors.
bridge=p/'east/bridge.c'
b=bridge.read_text()
b+='\nunsigned r15_depth(void){return r14_q_used(&fifo);}\n'
bridge.write_text(b)
# Preserve R11 selection/read/write operations. Report progress to each bounded visit.
repl('static void mem_service(void){','static int mem_service(void){')
repl('za_store(&r->get,get+R09_QUANTUM);\n        return;','za_store(&r->get,get+R09_QUANTUM);\n        return 1;')
repl('if(t==tracks)return;','if(t==tracks)return 0;')
repl('r09_next=(t+1)%tracks;return;','r09_next=(t+1)%tracks;return 1;')
repl('static void r11_service(void){','static int r11_service(void){')
repl('\n}\n/* Called on the background/control thread','\n    return 0;\n}\n/* Called on the background/control thread')
repl('if(!za_load(&running))return;\n    unsigned phase','if(!za_load(&running))return 0;\n    unsigned phase')
repl('{r11_stall_hits++;return;}','{r11_stall_hits++;return 0;}')
repl('r09_last=t;mem_service();uint32_t elapsed=plat_ticks24()-t;', 'r09_last=t;int work=mem_service();uint32_t elapsed=plat_ticks24()-t;')
repl('r09_worker_calls++;\n}', 'r09_worker_calls++;return work;\n}')
# Same horizon and channels. Source urgent below 2 callbacks; otherwise alternate based
# on earliest margin in output frames (storage rec/free converted to stereo frames).
# Work quantum is unchanged (SRC=128/256, storage=1024 bytes). Fairness: if blocked
# by synthetic blackout, try the other service, not spin. Deadline caps bound per visit.
sched=f"""
extern unsigned r15_depth(void);
static volatile uint32_t r15_visits,r15_steps,r15_peak,r15_nosrc,r15_nostore,r15_budget;
static void r15_schedule(void){{
 uint32_t t=plat_ticks24();
 for(unsigned i=0;i<{steps}u;i++){{
  unsigned depth=r15_depth(), margin=(storage.recorder.ring.cap-zb_available(&storage.recorder.ring))/4u;
  for(unsigned j=0;j<tracks;j++){{unsigned m=zb_available(&storage.reader[j].ring)/2u;if(m<margin)margin=m;}}
  int worked=0;
  if(depth<=512u || ({mode}u==1u && depth<=margin)){{worked=r14_service();if(!worked){{r15_nosrc++;worked=r11_service();}}}}
  else{{worked=r11_service();if(!worked){{r15_nostore++;worked=r14_service();}}}}
  if(!worked)break;
  r15_steps++;
  if(plat_ticks24()-t>={budget}u){{r15_budget++;break;}}
 }}
 uint32_t e=plat_ticks24()-t;if(e>r15_peak)r15_peak=e;r15_visits++;
}}
"""
repl('static void mem_start(void){',sched+'\nstatic void mem_start(void){')
assert s.count('r11_service();if(r14_service()){r11_service();}')==2
s=s.replace('r11_service();if(r14_service()){r11_service();}','r15_schedule();')
a.write_text(s)

"""Reorder existing bounded background quanta on distinct fused witness copy; never change thresholds or ring sizes."""
from pathlib import Path
import sys,shutil
base,dst=map(Path,sys.argv[1:3]);mode=sys.argv[3];assert mode in ('srcfirst','urgent','alternate')
shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
p=dst/'app.c';s=p.read_text()
a='r11_service();if(r14_service()){r11_service();}'
assert s.count(a)==2
if mode=='srcfirst':
 b='if(r14_service()){r11_service();}r11_service();'
else:
 if mode=='urgent':
  q=dst/'east/bridge.c';q.write_text(q.read_text()+'\nunsigned r37_src_available(void){return r14_q_used(&fifo);}\n')
  anchor='static void mem_start(void){'
  assert s.count(anchor)==1
  s=s.replace(anchor,'unsigned r37_src_available(void);\n'+anchor)
  condition='r37_src_available()<768u'
 else:
  anchor='static void mem_start(void){'
  assert s.count(anchor)==1
  s=s.replace(anchor,'static unsigned r37_turn;\n'+anchor)
  condition='(++r37_turn&1u)!=0u'
 b='if('+condition+'){if(r14_service()){r11_service();}r11_service();}else{r11_service();if(r14_service()){r11_service();}}'
s=s.replace(a,b);p.write_text(s)

"""Schedule same R11 operations and SRC quanta. Fix extra visits count:
storage needs ~3 x 1024B pages / source 256 outputs.
R14 only tries two on productive SRC visits; fair burst may be necessary.
"""
from pathlib import Path
import sys
a=Path(sys.argv[1])/'app.c';s=a.read_text();mode=int(sys.argv[2])
b=Path(sys.argv[1])/'east'/'bridge.c'
if mode>=4:
 x=b.read_text();b.write_text(x+'\nunsigned r15_depth(void){return r14_q_used(&fifo);}\n')
 s=s.replace('#include "east/bridge.h"','#include "east/bridge.h"\nextern unsigned r15_depth(void);')
 old='r11_service();if(r14_service()){r11_service();}'
 options={
  1:'r11_service();r14_service();r11_service();',
  2:'r11_service();r14_service();r11_service();r11_service();',
  3:'r11_service();r11_service();r14_service();r11_service();r11_service();',
  4:'if(r15_depth()<1024u){r14_service();r11_service();r11_service();}else{r11_service();r11_service();r14_service();r11_service();}',
  5:'if(r15_depth()<768u){r14_service();r11_service();r14_service();}else{r11_service();r11_service();r14_service();r11_service();}',
  6:'if(r15_depth()<768u){r14_service();r11_service();}else{r11_service();r11_service();r14_service();r11_service();r11_service();}',
 }
else:
 old='r11_service();if(r14_service()){r11_service();}'
 options={1:'r11_service();r14_service();r11_service();',2:'r11_service();r14_service();r11_service();r11_service();',3:'r11_service();r11_service();r14_service();r11_service();r11_service();'}
assert s.count(old)==2;s=s.replace(old,options[mode]);a.write_text(s)

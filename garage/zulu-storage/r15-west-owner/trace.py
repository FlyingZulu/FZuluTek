from pathlib import Path
import sys
p=Path(sys.argv[1]);b=p/'east'/'bridge.c';s=b.read_text()
a='int r14_service(void){'
s=s.replace(a,'''volatile uint32_t r15_site;
static volatile uint32_t r15_gap_max,r15_gap_begin,r15_gap_end,r15_gap_site,r15_seen,r15_prev,r15_prev_site;
static volatile uint32_t r15_trace[128][6];
int r14_service(void){
 uint32_t now=plat_ticks24();
 if(r15_prev&&now-r15_prev>r15_gap_max){r15_gap_max=now-r15_prev;r15_gap_begin=r15_prev;r15_gap_end=now;r15_gap_site=(r15_prev_site<<16)|r15_site;}
 r15_prev=now;r15_prev_site=r15_site;
''')
a=' r14_active=1;'
s=s.replace(a,''' r14_active=1;
 if(r15_seen<128u){
  unsigned i=r15_seen++;
  r15_trace[i][0]=plat_ticks24();r15_trace[i][1]=r14_q_used(&fifo);
  r15_trace[i][2]=r15_trace[i][0]-r15_prev;r15_trace[i][3]=r14_made;
  r15_trace[i][4]=r15_site;r15_trace[i][5]=r14_sticky;
 }
''')
b.write_text(s)
a=p/'app.c';s=a.read_text().replace('#include "east/bridge.h"','#include "east/bridge.h"\nextern volatile uint32_t r15_site;')
s=s.replace('if(r09_ready){\n        if(!za_load','if(r09_ready){\n        r15_site=1;\n        if(!za_load')
s=s.replace('        r11_lcd_calls++;','        r11_lcd_calls++;r15_site=2;')
s=s.replace('        lcd_fill(0,y,240,R11_SLICE,','        r15_site=3;\n        lcd_fill(0,y,240,R11_SLICE,')
a.write_text(s)

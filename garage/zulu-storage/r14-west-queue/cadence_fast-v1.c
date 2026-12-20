#include "cadence_fast.h"
#include <string.h>
#include "cadence_table.h"
void r14_fast_reset(r14_fast_src *s){if(s){memset(s,0,sizeof(*s));s->need=1;}}
unsigned r14_fast_required(const r14_fast_src *s,unsigned n){
 if(!s||!n||n>256||s->phase>=125||s->need<1||s->need>2||s->head>=80)return 0;
 return s->need+(s->phase+(n-1)*136u)/125u;
}
int r14_fast_process(r14_fast_src *s,const int16_t *in,unsigned ni,int32_t *out,unsigned no){
 unsigned required=r14_fast_required(s,no),i=0;
 if(!required||!in||!out||ni!=required)return 0;
 unsigned head=s->head,phase=s->phase,need=s->need;uint32_t clips=s->clips;
 for(unsigned n=0;n<no;n++){
  for(unsigned k=0;k<need;k++){
   head=head?head-1:79;
   int16_t x=in[i++];s->history[head]=x;s->history[head+80]=x;
  }
  const int16_t *c=coeff[phase],*h=s->history+head;
  int32_t a=0,b=0;
  /* Each even/odd absolute coefficient sum <65536, as guaranteed by
   * R30 table generator: every partial sum fits int32 for signed PCM16. */
  for(unsigned k=0;k<80;k+=8){
   a+=(int32_t)h[k]*c[k]; b+=(int32_t)h[k+1]*c[k+1];
   a+=(int32_t)h[k+2]*c[k+2]; b+=(int32_t)h[k+3]*c[k+3];
   a+=(int32_t)h[k+4]*c[k+4]; b+=(int32_t)h[k+5]*c[k+5];
   a+=(int32_t)h[k+6]*c[k+6]; b+=(int32_t)h[k+7]*c[k+7];
  }
  int64_t v=(int64_t)a+b;
  v=v>=0?(v+64)/128:-((-v+64)/128);
  if(v>8388607){v=8388607;clips++;}else if(v< -8388608){v=-8388608;clips++;}
  out[n]=(int32_t)v;
  /* p=136..260; exact R30 /125 and %125, no division. */
  unsigned p=phase+136;need=1;p-=125;if(p>=125){p-=125;need=2;}phase=p;
 }
 s->head=(uint16_t)head;s->phase=(uint16_t)phase;s->need=(uint16_t)need;s->clips=clips;
 return 1;
}

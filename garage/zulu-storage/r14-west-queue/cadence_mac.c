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
  /* int64 sum of all 80 products is exactly equal to R30's two
   * bounded int32 partial sums. C idiom emits Pi32v2 register-pair MAC
   * using compiler's standard lowering, no undocumented intrinsic/ASM. */
  int64_t v=0;
  v+=(int64_t)h[0]*c[0];
  v+=(int64_t)h[1]*c[1];
  v+=(int64_t)h[2]*c[2];
  v+=(int64_t)h[3]*c[3];
  v+=(int64_t)h[4]*c[4];
  v+=(int64_t)h[5]*c[5];
  v+=(int64_t)h[6]*c[6];
  v+=(int64_t)h[7]*c[7];
  v+=(int64_t)h[8]*c[8];
  v+=(int64_t)h[9]*c[9];
  v+=(int64_t)h[10]*c[10];
  v+=(int64_t)h[11]*c[11];
  v+=(int64_t)h[12]*c[12];
  v+=(int64_t)h[13]*c[13];
  v+=(int64_t)h[14]*c[14];
  v+=(int64_t)h[15]*c[15];
  v+=(int64_t)h[16]*c[16];
  v+=(int64_t)h[17]*c[17];
  v+=(int64_t)h[18]*c[18];
  v+=(int64_t)h[19]*c[19];
  v+=(int64_t)h[20]*c[20];
  v+=(int64_t)h[21]*c[21];
  v+=(int64_t)h[22]*c[22];
  v+=(int64_t)h[23]*c[23];
  v+=(int64_t)h[24]*c[24];
  v+=(int64_t)h[25]*c[25];
  v+=(int64_t)h[26]*c[26];
  v+=(int64_t)h[27]*c[27];
  v+=(int64_t)h[28]*c[28];
  v+=(int64_t)h[29]*c[29];
  v+=(int64_t)h[30]*c[30];
  v+=(int64_t)h[31]*c[31];
  v+=(int64_t)h[32]*c[32];
  v+=(int64_t)h[33]*c[33];
  v+=(int64_t)h[34]*c[34];
  v+=(int64_t)h[35]*c[35];
  v+=(int64_t)h[36]*c[36];
  v+=(int64_t)h[37]*c[37];
  v+=(int64_t)h[38]*c[38];
  v+=(int64_t)h[39]*c[39];
  v+=(int64_t)h[40]*c[40];
  v+=(int64_t)h[41]*c[41];
  v+=(int64_t)h[42]*c[42];
  v+=(int64_t)h[43]*c[43];
  v+=(int64_t)h[44]*c[44];
  v+=(int64_t)h[45]*c[45];
  v+=(int64_t)h[46]*c[46];
  v+=(int64_t)h[47]*c[47];
  v+=(int64_t)h[48]*c[48];
  v+=(int64_t)h[49]*c[49];
  v+=(int64_t)h[50]*c[50];
  v+=(int64_t)h[51]*c[51];
  v+=(int64_t)h[52]*c[52];
  v+=(int64_t)h[53]*c[53];
  v+=(int64_t)h[54]*c[54];
  v+=(int64_t)h[55]*c[55];
  v+=(int64_t)h[56]*c[56];
  v+=(int64_t)h[57]*c[57];
  v+=(int64_t)h[58]*c[58];
  v+=(int64_t)h[59]*c[59];
  v+=(int64_t)h[60]*c[60];
  v+=(int64_t)h[61]*c[61];
  v+=(int64_t)h[62]*c[62];
  v+=(int64_t)h[63]*c[63];
  v+=(int64_t)h[64]*c[64];
  v+=(int64_t)h[65]*c[65];
  v+=(int64_t)h[66]*c[66];
  v+=(int64_t)h[67]*c[67];
  v+=(int64_t)h[68]*c[68];
  v+=(int64_t)h[69]*c[69];
  v+=(int64_t)h[70]*c[70];
  v+=(int64_t)h[71]*c[71];
  v+=(int64_t)h[72]*c[72];
  v+=(int64_t)h[73]*c[73];
  v+=(int64_t)h[74]*c[74];
  v+=(int64_t)h[75]*c[75];
  v+=(int64_t)h[76]*c[76];
  v+=(int64_t)h[77]*c[77];
  v+=(int64_t)h[78]*c[78];
  v+=(int64_t)h[79]*c[79];
  /* Table abs sum <=73728, so |v|<=2415919104 < UINT32_MAX-64. */
  uint32_t sign=v<0,low=(uint32_t)v,mag=sign?0u-low:low,q=(mag+64u)>>7;
  if(sign){if(q>8388608u){q=8388608u;clips++;}out[n]=-(int32_t)q;}
  else{if(q>8388607u){q=8388607u;clips++;}out[n]=(int32_t)q;}
  unsigned p=phase+136;need=1;p-=125;if(p>=125){p-=125;need=2;}phase=p;
 }
 s->head=(uint16_t)head;s->phase=(uint16_t)phase;s->need=(uint16_t)need;s->clips=clips;
 return 1;
}

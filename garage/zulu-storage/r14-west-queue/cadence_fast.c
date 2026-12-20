#include "cadence_fast.h"
#include <string.h>
#include "cadence_table.h"
#if R14_FAST>=3 && !defined(PLAT_HOST)
#include "plat.h"
static int16_t ram_coeff[125][80] PLAT_POOL;
#define COEFF ram_coeff
#else
#define COEFF coeff
#endif
#if R14_FAST>=4 && !defined(PLAT_HOST)
#define HOT PLAT_RAM_CODE
#else
#define HOT
#endif
void r14_fast_reset(r14_fast_src *s){if(s){memset(s,0,sizeof(*s));s->need=1;
#if R14_FAST>=3 && !defined(PLAT_HOST)
 memcpy(ram_coeff,coeff,sizeof ram_coeff);
#endif
 }}
HOT unsigned r14_fast_required(const r14_fast_src *s,unsigned n){
 if(!s||!n||n>256||s->phase>=125||s->need<1||s->need>2||s->head>=80)return 0;
 return s->need+(s->phase+(n-1)*136u)/125u;
}
HOT int r14_fast_process(r14_fast_src *s,const int16_t *in,unsigned ni,int32_t *out,unsigned no){
 unsigned required=r14_fast_required(s,no),i=0;
 if(!required||!in||!out||ni!=required)return 0;
 unsigned head=s->head,phase=s->phase,need=s->need;uint32_t clips=s->clips;
 for(unsigned n=0;n<no;n++){
  for(unsigned k=0;k<need;k++){
   head=head?head-1:79;
   int16_t x=in[i++];s->history[head]=x;s->history[head+80]=x;
  }
  const int16_t *c=COEFF[phase],*h=s->history+head;
  int32_t a=0,b=0;
  /* Each even/odd absolute coefficient sum <65536, as guaranteed by
   * R30 table generator: every partial sum fits int32 for signed PCM16. */
  /* Explicitly unroll all 80 products; even/odd order remains exact. */
  a+=(int32_t)h[0]*c[0];
  b+=(int32_t)h[1]*c[1];
  a+=(int32_t)h[2]*c[2];
  b+=(int32_t)h[3]*c[3];
  a+=(int32_t)h[4]*c[4];
  b+=(int32_t)h[5]*c[5];
  a+=(int32_t)h[6]*c[6];
  b+=(int32_t)h[7]*c[7];
  a+=(int32_t)h[8]*c[8];
  b+=(int32_t)h[9]*c[9];
  a+=(int32_t)h[10]*c[10];
  b+=(int32_t)h[11]*c[11];
  a+=(int32_t)h[12]*c[12];
  b+=(int32_t)h[13]*c[13];
  a+=(int32_t)h[14]*c[14];
  b+=(int32_t)h[15]*c[15];
  a+=(int32_t)h[16]*c[16];
  b+=(int32_t)h[17]*c[17];
  a+=(int32_t)h[18]*c[18];
  b+=(int32_t)h[19]*c[19];
  a+=(int32_t)h[20]*c[20];
  b+=(int32_t)h[21]*c[21];
  a+=(int32_t)h[22]*c[22];
  b+=(int32_t)h[23]*c[23];
  a+=(int32_t)h[24]*c[24];
  b+=(int32_t)h[25]*c[25];
  a+=(int32_t)h[26]*c[26];
  b+=(int32_t)h[27]*c[27];
  a+=(int32_t)h[28]*c[28];
  b+=(int32_t)h[29]*c[29];
  a+=(int32_t)h[30]*c[30];
  b+=(int32_t)h[31]*c[31];
  a+=(int32_t)h[32]*c[32];
  b+=(int32_t)h[33]*c[33];
  a+=(int32_t)h[34]*c[34];
  b+=(int32_t)h[35]*c[35];
  a+=(int32_t)h[36]*c[36];
  b+=(int32_t)h[37]*c[37];
  a+=(int32_t)h[38]*c[38];
  b+=(int32_t)h[39]*c[39];
  a+=(int32_t)h[40]*c[40];
  b+=(int32_t)h[41]*c[41];
  a+=(int32_t)h[42]*c[42];
  b+=(int32_t)h[43]*c[43];
  a+=(int32_t)h[44]*c[44];
  b+=(int32_t)h[45]*c[45];
  a+=(int32_t)h[46]*c[46];
  b+=(int32_t)h[47]*c[47];
  a+=(int32_t)h[48]*c[48];
  b+=(int32_t)h[49]*c[49];
  a+=(int32_t)h[50]*c[50];
  b+=(int32_t)h[51]*c[51];
  a+=(int32_t)h[52]*c[52];
  b+=(int32_t)h[53]*c[53];
  a+=(int32_t)h[54]*c[54];
  b+=(int32_t)h[55]*c[55];
  a+=(int32_t)h[56]*c[56];
  b+=(int32_t)h[57]*c[57];
  a+=(int32_t)h[58]*c[58];
  b+=(int32_t)h[59]*c[59];
  a+=(int32_t)h[60]*c[60];
  b+=(int32_t)h[61]*c[61];
  a+=(int32_t)h[62]*c[62];
  b+=(int32_t)h[63]*c[63];
  a+=(int32_t)h[64]*c[64];
  b+=(int32_t)h[65]*c[65];
  a+=(int32_t)h[66]*c[66];
  b+=(int32_t)h[67]*c[67];
  a+=(int32_t)h[68]*c[68];
  b+=(int32_t)h[69]*c[69];
  a+=(int32_t)h[70]*c[70];
  b+=(int32_t)h[71]*c[71];
  a+=(int32_t)h[72]*c[72];
  b+=(int32_t)h[73]*c[73];
  a+=(int32_t)h[74]*c[74];
  b+=(int32_t)h[75]*c[75];
  a+=(int32_t)h[76]*c[76];
  b+=(int32_t)h[77]*c[77];
  a+=(int32_t)h[78]*c[78];
  b+=(int32_t)h[79]*c[79];
  /* Exact signed sum using overflow test on unsigned addition. In either
   * overflow direction the R30 result necessarily clips. Otherwise round
   * magnitude half-away from zero before clipping (same as R30). */
  uint32_t sum=(uint32_t)a+(uint32_t)b,sign=sum>>31;
  if((((uint32_t)a^sum)&((uint32_t)b^sum))>>31){
   out[n]=a<0?-8388608:8388607;clips++;
  }else{
   uint32_t mag=sign?0u-sum:sum;
   uint32_t q=(mag+64u)>>7;
   if(sign){if(q>8388608u){q=8388608u;clips++;}out[n]=-(int32_t)q;}
   else{if(q>8388607u){q=8388607u;clips++;}out[n]=(int32_t)q;}
  }
  unsigned p=phase+136;need=1;p-=125;if(p>=125){p-=125;need=2;}phase=p;
 }
 s->head=(uint16_t)head;s->phase=(uint16_t)phase;s->need=(uint16_t)need;s->clips=clips;
 return 1;
}

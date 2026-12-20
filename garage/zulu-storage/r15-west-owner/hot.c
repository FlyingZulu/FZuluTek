/* Diagnostic workload acceleration only: same PCM bytes, per-sample
 * independent checks, stereo REC words and FNV, no dropped observations.
 * This is not a FatFs/USB or synthesis optimisation. */
#include <stdint.h>
static inline int32_t load16(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int32_t)v-65536:(int32_t)v;}
static inline void store16(uint8_t *p,int32_t x){uint16_t v=(uint16_t)x;p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
unsigned r15_mix4(const uint8_t pcm[4][512],uint8_t *capture,int32_t *lr,unsigned b,uint32_t master,unsigned empty){
 unsigned bad=0;
 uint32_t f=(b*256u)%35072u;
 for(unsigned i=0;i<256u;i++,f++){
  int32_t a=load16(pcm[0]+2*i),c=load16(pcm[1]+2*i),d=load16(pcm[2]+2*i),e=load16(pcm[3]+2*i);
  if(!empty){
   unsigned phase=(f*17u+(f>>8)*29u)%511u;
   /* Same oracle as R14; 35072 is divisible by 256. f never wraps
      within a block. All four expected values checked; no sparse hash. */
   unsigned p1=phase+73u,p2=phase+146u,p3=phase+219u;
   if(p1>=511u)p1-=511u;if(p2>=511u)p2-=511u;if(p3>=511u)p3-=511u;
   bad+=(a!=745+(int32_t)phase);bad+=(c!=1745+(int32_t)p1);
   bad+=(d!=2745+(int32_t)p2);bad+=(e!=3745+(int32_t)p3);
  }
  int32_t s=a+c+d+e;
  store16(capture+4*i,s);store16(capture+4*i+2,s);
  lr[2*i]=lr[2*i+1]=s*(int32_t)master/16;
 }
 return bad;
}
void r15_refill(uint8_t *dst,unsigned put,unsigned t){
 for(unsigned k=0;k<2;k++){
  uint32_t f=(put/2+k*256u)%35072u;
  unsigned phase=(f*17u+(f>>8)*29u+t*73u)%511u;
  for(unsigned i=0;i<256;i++){
   store16(dst+k*512u+2*i,(int32_t)((t+1)*1000u)+(int32_t)phase-255);
   phase+=17;if(phase>=511)phase-=511;
  }
 }
}
uint32_t r15_hash_page(uint32_t h,const uint8_t *data){
 for(unsigned i=0;i<1024;i+=4){
  h=(h^data[i])*16777619u;h=(h^data[i+1])*16777619u;
  h=(h^data[i+2])*16777619u;h=(h^data[i+3])*16777619u;
 }
 return h;
}

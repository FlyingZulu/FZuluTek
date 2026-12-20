#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
unsigned r15_mix4(const uint8_t pcm[4][512],uint8_t *capture,int32_t *lr,unsigned b,uint32_t master,unsigned empty);
void r15_refill(uint8_t *dst,unsigned put,unsigned t);
uint32_t r15_hash_page(uint32_t h,const uint8_t *data);
static int32_t fixture(unsigned t,unsigned f){f%=35072u;return (int32_t)((t+1)*1000u)+(int32_t)((f*17u+(f>>8)*29u+t*73u)%511u)-255;}
static void to_pcm(uint8_t *p,int32_t x){uint16_t v=(uint16_t)x;p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static int32_t from_pcm(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int32_t)v-65536:(int32_t)v;}
static uint32_t rng=0x32342;static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(void){
 uint8_t pcm[4][512],cap[1024],ref[1024],page[1024],want[1024];int32_t lr[512],lref[512];unsigned badchecks=0;
 uint64_t checks=0;
 for(unsigned b=0;b<20000;b++){
  unsigned k=b<137?b:rnd(),master=rnd()%4097u,empty=b%29==0;
  for(unsigned t=0;t<4;t++)for(unsigned i=0;i<256;i++)to_pcm(pcm[t]+i*2,fixture(t,k*256u+i));
  if(b%3==0){unsigned t=rnd()%4,i=rnd()%256;pcm[t][2*i]^=1;}
  unsigned bad=0;
  for(unsigned i=0;i<256;i++){int32_t s=0;for(unsigned t=0;t<4;t++){int32_t x=from_pcm(pcm[t]+i*2);if(!empty&&x!=fixture(t,k*256+i))bad++;s+=x;}to_pcm(ref+4*i,s);to_pcm(ref+4*i+2,s);lref[2*i]=lref[2*i+1]=s*(int32_t)master/16;}
  unsigned cbad=r15_mix4((const uint8_t (*)[512])pcm,cap,lr,k,master,empty);assert(cbad==bad);badchecks+=bad;assert(!memcmp(cap,ref,sizeof cap)&&!memcmp(lr,lref,sizeof lr));
  unsigned put=rnd()&~1023u,t=rnd()%4;
  r15_refill(page,put,t);for(unsigned i=0;i<512;i++)to_pcm(want+i*2,fixture(t,put/2u+i));
  assert(!memcmp(page,want,1024));
  uint32_t h=rnd(),h0=h;for(unsigned i=0;i<1024;i++)h=(h^page[i])*16777619u;assert(h==r15_hash_page(h0,page));checks+=1024;
 }
 printf("%llu checked input PCM words; corruptions identified %u; 20000 page/hash/mix/REC comparisons exact\n",(unsigned long long)checks,badchecks);
}

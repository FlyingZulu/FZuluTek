/* Verify R30 exact Q23 stream and state equivalence, arbitrary split sizes.
 * No timing or physical claims. Uses unmodified R30 and R35 FIRs. */
#include "cadence.h"
#include "cadence_fast.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
static uint32_t rng=0x9c6ea172u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static int16_t pcm(unsigned test,unsigned i){
 if(test==0)return (int16_t)(i%96u*400-19000);
 if(test==1)return i&1u?INT16_MIN:INT16_MAX;
 if(test==2)return i%257u==0?INT16_MAX:0;
 if(test==3)return INT16_MIN;
 if(test==4)return INT16_MAX;
 return (int16_t)(next()&65535u);
}
static void state(const west_r30_src*a,const r14_fast_src*b){
 assert(a->head==b->head&&a->need==b->need&&a->phase==b->phase&&a->clips==b->clips);
 assert(!memcmp(a->history,b->history,sizeof a->history));assert(!memcmp(b->history,b->history+80,sizeof a->history));
}
int main(void){
 static const unsigned qs[]={1,17,32,64,128,255,256};
 uint64_t checked=0;unsigned clips=0,states=0;
 for(unsigned test=0;test<6;test++)for(unsigned qi=0;qi<sizeof qs/sizeof *qs;qi++){
  west_r30_src a;r14_fast_src b;west_r30_src_reset(&a);r14_fast_reset(&b);
  unsigned at=0; rng=0x9c6ea172u;
  for(unsigned k=0;k<256;k++){
   unsigned n=k%3==0?256:(next()%256)+1,ni=west_r30_src_required(&a,n);
   int16_t input[279];int32_t expected[256],actual[256];
   assert(ni<=279);for(unsigned i=0;i<ni;i++)input[i]=pcm(test,at+i);at+=ni;
   assert(west_r30_src_process(&a,input,ni,expected,n));
   unsigned in=0,out=0;
   while(out<n){
    unsigned m=n-out<qs[qi]?n-out:qs[qi],want=r14_fast_required(&b,m);
    assert(want&&in+want<=ni);
    assert(r14_fast_process(&b,input+in,want,actual+out,m));
    in+=want;out+=m;
   }
   assert(in==ni&&!memcmp(expected,actual,n*sizeof(int32_t)));state(&a,&b);
   r14_fast_src before=b; assert(!r14_fast_process(&b,input,0,actual,1));assert(!memcmp(&before,&b,sizeof b));
   checked+=n;states++;
  }
  clips+=a.clips;
 }
 printf("R38 exact outputs %llu, boundary states %u, clips %u; 6 inputs x 7 splits (1/17/32/64/128/255/256)\n",(unsigned long long)checked,states,clips);
}

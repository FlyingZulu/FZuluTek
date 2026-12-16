#include "zulu_macro_rnd.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 uint16_t src[384],out[384],again[384],inv[384],before[384],single[384];
 for(unsigned i=0;i<384;i++)src[i]=(uint16_t)(i*173u);
 memcpy(before,src,sizeof src);
 unsigned cases=0;
 for(unsigned f=0;f<=ZR_CHAOS;f++) for(unsigned mask=1;mask<64;mask++)
 for(unsigned first=0;first<64;first++) {
   unsigned count=64-first;
   assert(zr_generate(src,out,6,64,mask,first,count,f,0,123));
   assert(zr_generate(src,again,6,64,mask,first,count,f,0,123));
   assert(zr_generate(src,inv,6,64,mask,first,count,f,1,123));
   assert(!memcmp(out,again,sizeof out));
   for(unsigned r=0;r<6;r++)for(unsigned p=0;p<64;p++){
     unsigned i=r*64+p;
     if(!(mask&(1u<<r))||p<first)assert(out[i]==src[i]&&inv[i]==src[i]);
     else assert((unsigned)out[i]+inv[i]==65535u);
   }
   cases++;
 }
 assert(zr_generate(src,out,6,64,5,16,16,ZR_MIX,0,8));
 assert(zr_generate(src,single,6,64,4,16,16,ZR_MIX,0,8));
 for(unsigned p=0;p<64;p++)assert(out[128+p]==single[128+p]);
 for(unsigned i=0;i<384;i++)if(i<16||(i>=32&&i<144)||i>=160)assert(out[i]==src[i]);
 assert(!memcmp(src,before,sizeof src));
 for(unsigned i=0;i<384;i++)out[i]=42;
 assert(!zr_generate(src,out,6,64,64,0,64,0,0,0));
 assert(!zr_generate(src,out,6,64,1,63,2,0,0,0));
 assert(!zr_generate(src,out,6,64,1,0,0,0,0,0));
 assert(!zr_generate(src,out,6,64,1,0,64,4,0,0));
 assert(!zr_generate(src,out,6,64,1,0,64,0,2,0));
 assert(!zr_generate(src,src,6,64,1,0,64,0,0,0));
 for(unsigned i=0;i<384;i++)assert(out[i]==42);
 for(unsigned f=0;f<4;f++){
   assert(zr_generate(src,out,1,16,1,0,16,f,0,1));
   assert(zr_generate(src,again,1,16,1,0,16,f,0,2));
   assert(memcmp(out,again,16*sizeof *out));
 }
 assert(zr_generate(src,out,6,64,63,0,64,ZR_STEP,0,1));
 for(unsigned r=0;r<6;r++)assert(out[r*64]==out[r*64+1]);
 printf("PASS %u mask/range/family combinations; preview, INV, seed, row independence, invalid input, FING length, STEP. Pattern = %zu bytes.\n",cases,sizeof src);
 return 0;
}

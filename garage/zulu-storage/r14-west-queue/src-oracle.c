#include "cadence.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int main(int argc,char **argv){
 assert(argc==2);unsigned total=(unsigned)strtoul(argv[1],0,10);west_r30_src s;west_r30_src_reset(&s);
 int16_t input[279];int32_t output[256];unsigned in=0;uint32_t h=2166136261u;
 for(unsigned o=0;o<total;){
  unsigned n=total-o;if(n>256)n=256;unsigned ni=west_r30_src_required(&s,n);assert(ni&&ni<=279);
  for(unsigned i=0;i<ni;i++)input[i]=(int16_t)(((in+i)%96u)*400-19000);
  assert(west_r30_src_process(&s,input,ni,output,n));in+=ni;for(unsigned i=0;i<n;i++)h=(h^(uint32_t)output[i])*16777619u;o+=n;
 }
 printf("%u %u %u %u\n",in,total,s.clips,h);
}

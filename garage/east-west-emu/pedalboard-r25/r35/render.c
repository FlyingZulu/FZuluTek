/* Render actual R34 C or R33 fixed C with independent state. Hôte uniquement. */
#include "pb24.h"
#include "echo_live.h"
#include "fv_live.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#define SR 44100
#define N (SR*8)
static float l[N],r[N],ol[N],orr[N];
int main(int argc,char **argv){
 assert(argc==5);unsigned type=atoi(argv[1]);unsigned block=atoi(argv[4]);assert(block>0);
 FILE*f=fopen(argv[2],"rb");assert(f&&fread(l,sizeof(float),N,f)==N&&fread(r,sizeof(float),N,f)==N);fclose(f);
 size_t need=0;void*pool=NULL;
 if(type<PB_COUNT){
  pb_config p={.type=type,.rate=SR,.count=4,.mode=0,.value={60,60,60,60},.bpm=120,.head=0,.fbhead=2,.drive=35,.shape=50};pb24 s;
  need=pb24_bytes(&p);assert(need!=(size_t)-1);pool=malloc(need?need:1);assert(pool&&pb24_init(&s,&p,pool,need));
  for(size_t i=0;i<N;){size_t m=N-i<block?N-i:block;assert(pb24_process(&s,l+i,r+i,ol+i,orr+i,NULL,m));i+=m;}
 }else if(type==24){
  fv_state s;fv_live v={0};need=fv_bytes(FV_FM1);pool=malloc(need);assert(pool&&fv_init(&s,FV_FM1,pool,need));fv_set(&s,.6f,.6f,.6f,.6f);fv_live_reset(&v,&s);
  for(size_t i=0;i<N;){size_t m=N-i<block?N-i:block;fv_live_process(&v,&s,l+i,r+i,ol+i,orr+i,m);i+=m;}
 }else if(type==25){
  zulu_echo s;echo_live v={0};need=echo_bytes(SR);pool=malloc(need);assert(pool&&echo_init(&s,SR,pool,need));echo_set(&s,.6f,.6f,.6f,.6f);echo_live_reset(&v,&s);
  for(size_t i=0;i<N;){size_t m=N-i<block?N-i:block;echo_live_process(&v,&s,l+i,r+i,ol+i,orr+i,m);i+=m;}
 }else return 2;
 free(pool);for(size_t i=0;i<N;i++)assert(isfinite(ol[i])&&isfinite(orr[i]));
 f=fopen(argv[3],"wb");assert(f&&fwrite(ol,sizeof(float),N,f)==N&&fwrite(orr,sizeof(float),N,f)==N);fclose(f);
 printf("%u,%zu,%u,%u\n",type,need,(unsigned)sizeof(pr),block);return 0;
}

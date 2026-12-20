#include "cadence.h"
#include "cadence_fast.h"
#include "queue.h"
#include "cadence_table.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <sched.h>
static uint32_t rng=0x8bc34a1du;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static unsigned long long words,blocks;
static void states(const west_r30_src*a,const r14_fast_src*b){
 assert(a->head==b->head&&a->phase==b->phase&&a->need==b->need&&a->clips==b->clips);
 assert(!memcmp(a->history,b->history,sizeof a->history));assert(!memcmp(b->history,b->history+80,sizeof a->history));
}
static void compare(unsigned runs,unsigned pattern){
 west_r30_src a;r14_fast_src b;west_r30_src_reset(&a);r14_fast_reset(&b);
 int16_t input[279];int32_t o[256],p[256];
 for(unsigned i=0;i<runs;i++){
  unsigned n=1+rnd()%256,u=west_r30_src_required(&a,n);
  assert(u==r14_fast_required(&b,n)&&u<=279);
  for(unsigned j=0;j<u;j++){
   uint32_t r=rnd();
   input[j]=(int16_t)(pattern==0?(int32_t)(r&65535u):(pattern==1?(r&1?32767:-32768):(pattern==2?(i+j)%17==0?32767:0:(pattern==3?32767:-32768))));
  }
  west_r30_src aa=a;r14_fast_src bb=b;
  assert(!west_r30_src_process(&a,input,u-1,o,n)&&!r14_fast_process(&b,input,u-1,p,n));
  assert(!memcmp(&a,&aa,sizeof a)&&!memcmp(&b,&bb,sizeof b));
  assert(west_r30_src_process(&a,input,u,o,n)&&r14_fast_process(&b,input,u,p,n));
  assert(!memcmp(o,p,n*4));states(&a,&b);words+=n;blocks++;
 }
}
/* Every phase, extreme aligned coefficient signs and wrap head, exact
   reference sum compared; same invariant on int32 partition absolute bound. */
static void hostile(void){
 for(unsigned phase=0;phase<125;phase++){
  unsigned abs0=0,abs1=0;
  for(unsigned k=0;k<80;k++)if(k&1)abs1+=abs(coeff[phase][k]);else abs0+=abs(coeff[phase][k]);
  assert(abs0<65536&&abs1<65536);
  for(unsigned head=0;head<80;head++)for(unsigned neg=0;neg<2;neg++){
   west_r30_src a;r14_fast_src b;west_r30_src_reset(&a);r14_fast_reset(&b);
   a.phase=b.phase=phase;a.head=b.head=head;
   for(unsigned k=0;k<80;k++){int16_t v=((coeff[phase][k]>=0)^neg)?32767:-32768;unsigned j=(head+79+k)%80;a.history[j]=b.history[j]=b.history[j+80]=v;}
   int16_t input[1]={((coeff[phase][0]>=0)^neg)?32767:-32768};int32_t o,p;
   assert(west_r30_src_process(&a,input,1,&o,1)&&r14_fast_process(&b,input,1,&p,1));
   assert(o==p);states(&a,&b);words++;blocks++;
  }
 }
}
#define TOTAL (1u<<20)
static r14_queue q;
static void *producer(void *x){(void)x;unsigned n=0;int32_t b[71];while(n<TOTAL){unsigned k=TOTAL-n;if(k>71)k=71;for(unsigned i=0;i<k;i++)b[i]=(int32_t)(n+i);if(r14_q_write(&q,b,k))n+=k;else sched_yield();}return 0;}
static void *consumer(void *x){(void)x;unsigned n=0;int32_t b[53];while(n<TOTAL){unsigned k=TOTAL-n;if(k>53)k=53;if(r14_q_read(&q,b,k)){for(unsigned i=0;i<k;i++)assert(b[i]==(int32_t)(n+i));n+=k;}else sched_yield();}return 0;}
static void test_queue(void){
 int32_t a[256]={0},b[256];r14_q_init(&q,UINT32_MAX-511u);assert(!r14_q_read(&q,b,1));assert(r14_q_write(&q,a,256));assert(!r14_q_read(&q,b,257));assert(r14_q_used(&q)==256);assert(r14_q_read(&q,b,256));assert(!memcmp(a,b,sizeof a));assert(r14_q_used(&q)==0);
 for(unsigned i=0;i<R14_CAP/256;i++)assert(r14_q_write(&q,a,256));
 assert(!r14_q_write(&q,a,1));assert(r14_q_used(&q)==R14_CAP);
 for(unsigned i=0;i<R14_CAP/256;i++)assert(r14_q_read(&q,b,256));
 assert(!r14_q_used(&q));r14_q_init(&q,UINT32_MAX-8192u);pthread_t p,c;assert(!pthread_create(&p,0,producer,0)&&!pthread_create(&c,0,consumer,0));assert(!pthread_join(p,0)&&!pthread_join(c,0));assert(!r14_q_used(&q));printf("SPSC %u exact words, wrap/refusal/empty/full PASS\n",TOTAL);
}
int main(void){for(unsigned p=0;p<5;p++)compare(4000,p);hostile();test_queue();printf("R30 vs fast exact %llu Q23 words / %llu blocks, phases/state/clip/refusal PASS\n",words,blocks);}

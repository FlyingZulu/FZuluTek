/* Reference sequence and wrap, plus concurrent C11 SPSC producer/consumer.
 * Test on host does not certify target IRQ timing. Queue is private to producer
 * and consumer; buffers disjoint, no consumer of unpublished samples. */
#include "queue.h"
#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
static r14_queue q;
static uint32_t rng=0x69edb1a3;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static int32_t value(uint32_t n){return (int32_t)(n*1103515245u+12345u);}
static const uint32_t N=1024u*1024u;
static void *producer(void *unused){(void)unused;uint32_t p=0;int32_t buf[257];while(p<N){unsigned n=1u+(p%257u);if(n>N-p)n=N-p;for(unsigned i=0;i<n;i++)buf[i]=value(p+i);if(r14_q_write(&q,buf,n))p+=n;else sched_yield();}return 0;}
static void *consumer(void *unused){(void)unused;uint32_t g=0;int32_t buf[131];while(g<N){unsigned n=1u+(g%131u);if(n>N-g)n=N-g;if(r14_q_read(&q,buf,n)){for(unsigned i=0;i<n;i++)assert(buf[i]==value(g+i));g+=n;}else sched_yield();}return 0;}
int main(void){
 uint64_t checked=0;uint32_t rejects=0;
 int32_t buf[R14_CAP+1],out[R14_CAP+1];
 for(unsigned offset=0;offset<R14_CAP;offset++){
  r14_q_init(&q,UINT32_MAX-(R14_CAP-1)+offset);
  uint32_t p=0,g=0;
  for(unsigned j=0;j<200;j++){
   unsigned n=next()%(R14_CAP+1)+1;unsigned used=p-g;
   if(next()&1){for(unsigned i=0;i<n;i++)buf[i]=value(p+i);int ok=r14_q_write(&q,buf,n);assert(ok==(n<=R14_CAP-used));if(ok)p+=n;else rejects++;}
   else{memset(out,0xa5,sizeof out);int ok=r14_q_read(&q,out,n);assert(ok==(n<=used));if(ok){for(unsigned i=0;i<n;i++)assert(out[i]==value(g+i));g+=n;checked+=n;}else{assert((uint32_t)out[0]==0xa5a5a5a5u);rejects++;}}
   assert(r14_q_used(&q)==p-g);
  }
  assert(!r14_q_read(&q,NULL,1)&&!r14_q_write(&q,NULL,1));
  assert(!r14_q_read(&q,out,0)&&!r14_q_write(&q,buf,0));
 }
 pthread_t t1,t2;r14_q_init(&q,UINT32_MAX-31);
 assert(!pthread_create(&t1,NULL,producer,NULL));assert(!pthread_create(&t2,NULL,consumer,NULL));
 assert(!pthread_join(t1,NULL));assert(!pthread_join(t2,NULL));assert(r14_q_used(&q)==0);
 printf("queue exact: %llu randomized samples, %u refused operations, %u concurrent samples\n",(unsigned long long)checked,rejects,N);
}

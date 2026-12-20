/* Compile with actual Garage boost.c included: exercise private PCM
 * ring copy/publish/release directly under two separate owner threads. */
#include "boost.c"
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
enum { N=16*1024*1024 };
static uint8_t pool[57344];
static zb_ring q;
static uint8_t val(unsigned i){return (uint8_t)((i*71u+(i>>11))%251u);}
static void *producer(void *a){
 (void)a; uint8_t b[4096]; unsigned pos=0;
 while(pos<N){
  unsigned n=1+(pos*11u%sizeof b);if(n>N-pos)n=N-pos;
  if(q.cap-zb_available(&q)<n){sched_yield();continue;}
  for(unsigned i=0;i<n;i++)b[i]=val(pos+i);
  ring_write(&q,b,n);pos+=n;
 }
 return NULL;
}
static void *consumer(void *a){
 (void)a; uint8_t b[1536]; unsigned pos=0;
 while(pos<N){
  unsigned n=1+(pos*17u%sizeof b);if(n>N-pos)n=N-pos;
  if(zb_available(&q)<n){sched_yield();continue;}
  ring_copy(&q,b,n);
  for(unsigned i=0;i<n;i++)assert(b[i]==val(pos+i));
  ring_consume(&q,n);pos+=n;
 }
 return NULL;
}
int main(void){
 const unsigned caps[]={26624,28672,53248,57344};for(unsigned k=0;k<4;k++){unsigned cap=caps[k];
  q.bytes=pool;q.cap=cap;ring_init(&q);
  za_store(&q.put,UINT32_MAX-1000u);za_store(&q.get,UINT32_MAX-1000u);
  q.put_off=q.get_off=cap-311;
  pthread_t p,c;assert(!pthread_create(&p,NULL,producer,NULL));assert(!pthread_create(&c,NULL,consumer,NULL));
  assert(!pthread_join(p,NULL));assert(!pthread_join(c,NULL));assert(zb_available(&q)==0 && q.put_off==q.get_off);
  printf("PASS fragmented SPSC cap=%u bytes=%u uint32 wrap, physical cursor wrap, exact\n",cap,N);
 }
}

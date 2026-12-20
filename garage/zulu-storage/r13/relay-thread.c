#define _POSIX_C_SOURCE 200809L
#include "bb_rec_pool.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>
#include <unistd.h>
static bb_rec_pool p;
static float *source;
static unsigned frames, rate, stall, received, accepted, maxq, overflow;
static uint64_t start, peak, sum, calls, consumer_cpu;
static atomic_bool done;
static uint64_t ns(clockid_t c){struct timespec t;assert(!clock_gettime(c,&t));return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static void waituntil(uint64_t n){struct timespec t={n/1000000000,n%1000000000};while(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&t,0)!=0){}}
static void *writer(void *arg){
 (void)arg; FILE *f=tmpfile();assert(f);uint64_t cpu=ns(CLOCK_THREAD_CPUTIME_ID);float inter[BB_REC_CHUNK*2];
 for(;;){
   if(ns(CLOCK_MONOTONIC)<start+(uint64_t)stall*1000000){waituntil(start+(uint64_t)stall*1000000);continue;}
   bb_rec_view v;
   if(!bb_rec_peek(&p,&v)){if(atomic_load_explicit(&done,memory_order_acquire)&&!bb_rec_peek(&p,&v))break;waituntil(ns(CLOCK_MONOTONIC)+1000000);continue;}
   assert(v.session==1&&received+v.n<=frames);
   for(unsigned j=0;j<v.n;j++){inter[2*j]=v.l[j];inter[2*j+1]=v.r[j];}
   assert(!memcmp(source+2*received,inter,v.n*8));assert(fwrite(inter,8,v.n,f)==v.n);assert(!fflush(f));
   received+=v.n;assert(bb_rec_ack(&p,v.session,v.seq));assert(!bb_rec_ack(&p,v.session,v.seq));
 }
 assert(!fsync(fileno(f)));rewind(f);unsigned pos=0;while(pos<received){unsigned n=received-pos>BB_REC_CHUNK?BB_REC_CHUNK:received-pos;assert(fread(inter,8,n,f)==n);assert(!memcmp(inter,source+2*pos,n*8));pos+=n;}
 fclose(f);consumer_cpu=ns(CLOCK_THREAD_CPUTIME_ID)-cpu;return NULL;
}
int main(int argc,char **argv){
 assert(argc==4||argc==5);int stream=argc==5;float live[512];rate=atoi(argv[2]);stall=atoi(argv[3]);FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);long bytes=ftell(f);assert(bytes>0&&bytes%8==0);rewind(f);frames=bytes/8;source=malloc(bytes);assert(source&&fread(source,1,bytes,f)==(size_t)bytes);fclose(f);
 if(stream)assert(fread(live,8,frames<256?frames:256,stdin)==(frames<256?frames:256));
 assert(bb_rec_init(&p)&&bb_rec_begin(&p,1));atomic_init(&done,0);start=ns(CLOCK_MONOTONIC)+20000000;pthread_t t;assert(!pthread_create(&t,NULL,writer,NULL));
 float l[256],r[256];
 for(unsigned pos=0;pos<frames;){
   unsigned n=frames-pos<256?frames-pos:256;waituntil(start+(uint64_t)pos*1000000000/rate);
   if(stream&&pos)assert(fread(live,8,n,stdin)==n);
   if(stream)assert(!memcmp(live,source+2*pos,n*8));
   uint64_t a=ns(CLOCK_MONOTONIC);
   const float *pcm=stream?live:source+2*pos;for(unsigned i=0;i<n;i++){l[i]=pcm[2*i];r[i]=pcm[2*i+1];}
   if(!overflow){bb_rec_result s=bb_rec_write(&p,l,r,n);accepted+=s.accepted;if(s.status!=BB_REC_OK){assert(s.status==BB_REC_FULL);overflow++;}}
   unsigned q=atomic_load(&p.head)-atomic_load(&p.tail);if(q>maxq)maxq=q;
   uint64_t dt=ns(CLOCK_MONOTONIC)-a;if(dt>peak)peak=dt;sum+=dt;calls++;pos+=n;
 }
 bb_rec_stop(&p);atomic_store_explicit(&done,1,memory_order_release);assert(!pthread_join(t,NULL));assert(received==accepted);assert((stall<1200&&!overflow&&accepted==frames)||(stall>=1500&&overflow&&accepted<frames));
 struct rusage ru;getrusage(RUSAGE_SELF,&ru);
 printf("stream=%d rate=%u blackout=%u frames=%u exact=%u overflow=%u max_slots=%u pool_B=%zu callback_peak_ns=%llu callback_mean_ns=%llu consumer_cpu_ns=%llu host_rss_KiB=%ld\n",stream,rate,stall,frames,received,overflow,maxq,sizeof p,(unsigned long long)peak,(unsigned long long)(sum/calls),(unsigned long long)consumer_cpu,ru.ru_maxrss);
 assert(bb_rec_begin(&p,2));assert(!bb_rec_ack(&p,1,0));bb_rec_stop(&p);free(source);
}

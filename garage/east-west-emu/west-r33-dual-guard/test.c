#include "guard.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
static void pcm(unsigned block,uint8_t *p){for(unsigned i=0;i<R33_N;i++){unsigned f=(block*256u+i)%35072u;int s=0;for(unsigned t=0;t<4;t++)s+=(int)((t+1)*1000u)+(int)((f*17u+(f>>8)*29u+t*73u)%511u)-255;for(unsigned ch=0;ch<2;ch++){p[4*i+2*ch]=s&255;p[4*i+2*ch+1]=(s>>8)&255;}}}
static void reference(r33_state*s,const uint8_t*p,float*l,float*r){for(unsigned i=0;i<R33_N;i++){unsigned u=p[4*i]|(unsigned)p[4*i+1]<<8;l[i]=r[i]=(u>=32768?(int)u-65536:(int)u)*(1.f/32768.f);}r36_ring_process(&s->ring,l,r,l,r,R33_N);assert(pb24_process(&s->multi,l,r,l,r,0,R33_N));assert(pb24_process(&s->pulse,l,r,l,r,0,R33_N));}
static void flip(float *v){uint32_t x;memcpy(&x,v,4);x^=128u;memcpy(v,&x,4);}
static double now(void){struct timespec t;assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);return t.tv_sec+t.tv_nsec/1e9;}
int main(void){
 static r33_guard g;static r33_state ref,before;uint8_t p[1024];float l[256],r[256],a[256],b[256];
 assert(r33_init(&g));assert(r33_can_offload(&g));memcpy(&ref,&g.committed,sizeof ref);
 unsigned exact=0;double guard_us=0,render_us=0,ref_us=0,max_guard=0;
 for(unsigned k=0;k<10240;k++){pcm(k,p);double t=now();reference(&ref,p,a,b);ref_us+=(now()-t)*1e6;
  t=now();assert(r33_submit(&g,p,256));double s=now();assert(r33_render(&g.job));double e=now();assert(r33_join(&g,p,256,1,1,l,r)==R33_ACCEPT);double u=now();
  double x=((s-t)+(u-e))*1e6;guard_us+=x;if(x>max_guard)max_guard=x;render_us+=(e-s)*1e6;
  assert(!memcmp(l,a,sizeof l)&&!memcmp(r,b,sizeof r));assert(!memcmp(&g.committed,&ref,sizeof ref));exact+=512;
 }
 printf("healthy 10240 blocks %u float samples bit-exact and full local ABI state exact; host sizes state=%zu job=%zu guard=%zu B; reference %.3f us, guarded-worker %.3f us, submit+join %.3f us, peak wall %.3f us\n",exact,sizeof ref,sizeof g.job,sizeof g,ref_us/10240,render_us/10240,guard_us/10240,max_guard);
 unsigned replay=0,refuse=0,unknown=0;
 for(unsigned kind=0;kind<9;kind++)for(unsigned budget=0;budget<2;budget++){
  assert(r33_init(&g));pcm(97,p);memcpy(&before,&g.committed,sizeof before);memcpy(&ref,&before,sizeof ref);reference(&ref,p,a,b);
  assert(r33_submit(&g,p,256));int joined=1;
  if(kind==0){g.job.pcm[73]^=1;assert(!r33_render(&g.job));}
  else if(kind==1){g.job.state.ring.s+=.01f;assert(!r33_render(&g.job));}
  else {assert(r33_render(&g.job));switch(kind){
  case 2:flip(&g.job.l[127]);break;
  case 3:flip(&g.job.state.ring.s);break;
  case 4:g.job.seq--;break;
  case 5:g.job.seal^=1;break;
  case 6:joined=0;break;
  case 7:g.job.l[3]=NAN;g.job.seal=r33_seal(&g.job);break;
  case 8:flip(&g.job.l[111]);g.job.seal=r33_seal(&g.job);break;
  }}
  memset(l,0x5a,sizeof l);memset(r,0x5a,sizeof r);
  int ret=r33_join(&g,p,256,joined,budget,l,r);
  if(kind==8){assert(ret==R33_ACCEPT&&memcmp(l,a,sizeof l));unknown++;continue;}
  if(kind!=6&&budget){assert(ret==R33_REPLAY);assert(!memcmp(l,a,sizeof l)&&!memcmp(r,b,sizeof r));assert(!memcmp(&g.committed,&ref,sizeof ref)&&!g.healthy&&!r33_can_offload(&g));replay++;}
  else{assert(ret==R33_REFUSE&&!g.record_ok&&!g.healthy);assert(!memcmp(&g.committed,&before,sizeof before));assert(!r33_submit(&g,p,256));for(unsigned i=0;i<sizeof l;i++)assert(((uint8_t*)l)[i]==0x5a&&((uint8_t*)r)[i]==0x5a);if(kind==6)assert(g.quarantined);refuse++;}
 }
 printf("fault cases: exact replay=%u; sticky refusal=%u; self-consistent finite corruption accepted=%u (known limitation)\n",replay,refuse,unknown);
 /* One bit after sealing: exhaustive over output bytes for one real block. */
 unsigned detections=0;assert(r33_init(&g));pcm(0,p);assert(r33_submit(&g,p,256));assert(r33_render(&g.job));
 uint32_t seal=g.job.seal;unsigned char* buf=(unsigned char*)g.job.l;
 for(unsigned i=0;i<sizeof g.job.l;i++)for(unsigned bit=0;bit<8;bit++){buf[i]^=1u<<bit;assert(r33_seal(&g.job)!=seal);buf[i]^=1u<<bit;detections++;}
 printf("CRC single-bit changes in one left block detected %u/%u\n",detections,detections);
 assert(!r33_replay_fits(110042,139264,182223-110042,0)); /* illustrative strict R32: observed difference, not certified bound */
 assert(!r33_replay_fits(139264,139264,1,0));assert(!r33_replay_fits(0,139264,0,1));assert(r33_replay_fits(40000,139264,60000,10000));assert(!r33_replay_fits(1,2,UINT32_MAX,UINT32_MAX));
 printf("deadline gate 5/5 checks; no certified physical replay bound\n");
 return 0;
}

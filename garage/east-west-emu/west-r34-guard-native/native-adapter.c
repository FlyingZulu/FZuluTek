/* Diagnostic adapter only; DSP kernels are original pinned donors. */
#include "stress.h"
#include "guard.h"
#include "plat.h"
#include <string.h>
#ifndef R34_FAULT
#define R34_FAULT 0
#endif
static r33_guard g;
#ifdef R34_BORROW
#define READ_L (g.job.l)
#define READ_R (g.job.r)
#define OUT_L ((float*)0)
#define OUT_R ((float*)0)
#else
static float l[256],r[256];
#define OUT_L l
#define OUT_R r
#define READ_L l
#define READ_R r
#endif
static const uint8_t *input;
static unsigned count,offloaded,enabled,last_probe;
static volatile uint32_t work_ok,jobseq;
static volatile uint32_t r32_jobs,r32_ok,r32_serial,r32_fallback,r32_job_peak,r32_wait_peak,r32_submit_peak,r32_join_peak;
static volatile uint32_t r32_hash=2166136261u,r32_prefix_hash=2166136261u,r32_prefix_n,r32_cpu2_on,r32_bad,r32_why,r32_stack,r32_guard;
static volatile uint32_t r34_refused,r34_quarantine,r34_fault,r34_active,r34_late,r34_submit_reject;
#ifdef R34_BUDGET
/* A measured diagnostic reserve, NOT a certified worst-case bound.
   SDK wait still has its original 8ms limit; this refuses late RESULTS. */
static uint32_t block_start;
void r34_begin(uint32_t t){block_start=t;}
enum { DEADLINE=139264u, RESERVE=16000u };
#endif
static uint32_t hash_word(uint32_t h,float f){union{float f;uint32_t u;}v;v.f=f;return (h^v.u)*16777619u;}
int r08_fx_start(unsigned profile){return profile==3&&r33_init(&g);}
int r08_fx_run(const uint8_t *pcm,unsigned n){(void)pcm;(void)n;return 0;} /* never used by native harness */
unsigned r08_fx_bytes(void){return sizeof g
#ifndef R34_BORROW
 +sizeof l+sizeof r
#endif
 ;}
static void render_job(uint32_t seq){
 uint32_t t=plat_ticks24();plat_cpu2_sync();
 work_ok=(g.job.seq==seq)&&r33_render(&g.job);
#ifdef R34_BUDGET
 if(R34_FAULT==4&&seq==97u){while(plat_ticks24()-t<132000u){}r34_fault++;}
#endif
 plat_cpu2_sync();
 uint32_t d=plat_ticks24()-t;if(d>r32_job_peak)r32_job_peak=d;
}
void r32_start(void){enabled=plat_cpu2_set(1)==0;r32_cpu2_on=plat_cpu2_on();r32_why=plat_cpu2_gave_up();r34_active=enabled;}
void r32_submit(const uint8_t *pcm,unsigned n){
 uint32_t t=plat_ticks24();input=pcm;count=n;work_ok=0;offloaded=0;
 if(!enabled||!r33_can_offload(&g)||!r33_submit(&g,pcm,n)){r34_submit_reject++;return;}
 jobseq=g.job.seq;plat_cpu2_sync();
 offloaded=plat_cpu2_on()&&plat_cpu2_run(render_job,jobseq);
 if(offloaded)r32_jobs++;
 else r34_submit_reject++;
 uint32_t d=plat_ticks24()-t;if(d>r32_submit_peak)r32_submit_peak=d;
}
int r32_join(void){
 uint32_t t=plat_ticks24();int rc=-1;
 if(offloaded){uint32_t w=plat_ticks24();rc=plat_cpu2_wait();uint32_t d=plat_ticks24()-w;if(d>r32_wait_peak)r32_wait_peak=d;}
 // wait=0 is the only success we accept; on failure never inspect or reuse job
 plat_cpu2_sync();
 if(R34_FAULT==1&&offloaded&&!rc&&jobseq==97u){union{float f;uint32_t u;}v;v.f=g.job.l[127];v.u^=128u;g.job.l[127]=v.f;r34_fault++;}
 if(R34_FAULT==2&&offloaded&&!rc&&jobseq==97u){g.job.complete=0;r34_fault++;}
 if(R34_FAULT==3&&offloaded&&!rc&&jobseq==97u){g.job.state.ring.s+=.01f;r34_fault++;}
 #ifdef R34_BUDGET
 if(plat_ticks24()-block_start>=DEADLINE-RESERVE){r34_late++;work_ok=0;}
#endif
 // No certified same-block rerender budget. Refuse rather than claim correct output.
 if(!offloaded||rc||!work_ok||r33_join(&g,input,count,1,0,OUT_L,OUT_R)!=R33_ACCEPT){
  if(g.armed) (void)r33_join(&g,input,count,0,0,OUT_L,OUT_R);
  r34_refused++;r34_quarantine=g.quarantined;r32_guard++;enabled=0;r34_active=0;return 0;
 }
 #ifdef R34_BUDGET
 if(plat_ticks24()-block_start>=DEADLINE){r34_late++;r34_refused++;enabled=0;r34_active=0;return 0;}
#endif
 r32_ok++;
 uint32_t h=r32_hash;for(unsigned i=0;i<count;i++){h=hash_word(h,READ_L[i]);h=hash_word(h,READ_R[i]);}
 r32_hash=h;if(jobseq<=128u){r32_prefix_n=jobseq;r32_prefix_hash=h;}
 uint32_t d=plat_ticks24()-t;if(d>r32_join_peak)r32_join_peak=d;
 return 1;
}
void r32_probe(void){r32_cpu2_on=plat_cpu2_on();r32_bad=plat_cpu2_bad();r32_why=plat_cpu2_gave_up();if(jobseq-last_probe>=512u){r32_stack=plat_cpu2_stack();last_probe=jobseq;}}

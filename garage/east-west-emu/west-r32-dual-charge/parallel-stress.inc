/* R32 witness adapter only. The original R03 stress processors are unchanged.
 * FX stress bus and EAST/FLY/SRC-consume bus do not share signal or state.
 * This is not permission to move actual post/feedback effects across dependencies.
 * Only zero-pool PB instances can be snapshotted. After SDK wait has held a
 * failed worker, restore the previous state and rerender exactly once on CPU0. */
#ifndef PLAT_HOST
#include "plat.h"
#include <string.h>
#ifndef R32_MODE
#define R32_MODE 0
#endif
static pb24 saved_multi,saved_pulse;
static r36_ring saved_rm;
static const uint8_t *job_pcm;
static unsigned job_n;
static volatile uint32_t job_seq,job_done,job_ok;
static unsigned offloaded,enabled,last_probe;
static volatile uint32_t r32_jobs,r32_ok,r32_serial,r32_fallback,r32_job_peak,r32_wait_peak,r32_submit_peak,r32_join_peak;
static volatile uint32_t r32_hash=2166136261u,r32_prefix_hash=2166136261u,r32_prefix_n,r32_cpu2_on,r32_bad,r32_why,r32_stack,r32_guard;
static uint32_t hash_word(uint32_t h,float f){union{float f;uint32_t u;}v;v.f=f;return (h^v.u)*16777619u;}
static void render_job(uint32_t seq){
 uint32_t t=plat_ticks24();
 unsigned ok=r08_fx_run(job_pcm,job_n);
 job_ok=ok;job_done=seq;
 uint32_t d=plat_ticks24()-t;if(d>r32_job_peak)r32_job_peak=d;
}
void r32_start(void){
 if(multi.line_count||pulse.line_count){r32_guard++;return;}
 if(R32_MODE==1||R32_MODE==2){
  enabled=plat_cpu2_set(1)==0;
  r32_cpu2_on=plat_cpu2_on();r32_why=plat_cpu2_gave_up();
 }
}
void r32_submit(const uint8_t *pcm,unsigned n){
 uint32_t t=plat_ticks24();
 job_pcm=pcm;job_n=n;job_done=0;job_ok=0;++job_seq;
 saved_multi=multi;saved_pulse=pulse;saved_rm=rm;
 if(multi.line_count||pulse.line_count){r32_guard++;offloaded=0;return;}
 offloaded=enabled&&plat_cpu2_on()&&plat_cpu2_run(render_job,job_seq);
 if(offloaded)r32_jobs++;
 else{render_job(job_seq);r32_serial++;}
 uint32_t d=plat_ticks24()-t;if(d>r32_submit_peak)r32_submit_peak=d;
}
static int valid(void){
 if(job_done!=job_seq||!job_ok)return 0;
 for(unsigned i=0;i<job_n;i++)if(!__builtin_isfinite(l[i])||!__builtin_isfinite(r[i])||l[i]>64.f||l[i]<-64.f||r[i]>64.f||r[i]<-64.f)return 0;
 return 1;
}
int r32_join(void){
 uint32_t t=plat_ticks24();
 int rc=0;
 if(offloaded){uint32_t w=plat_ticks24();rc=plat_cpu2_wait();uint32_t d=plat_ticks24()-w;if(d>r32_wait_peak)r32_wait_peak=d;}
 // Synthetic application-side bad-result injection after a completed job.
 if(R32_MODE==2&&offloaded&&job_seq==97u)job_done=0;
 if(rc||!valid()){
  r32_fallback++;
  if(!rc)r32_guard++;
  enabled=0;if(plat_cpu2_on())plat_cpu2_set(0);
  multi=saved_multi;pulse=saved_pulse;rm=saved_rm;job_done=0;job_ok=0;
  render_job(job_seq);
  if(!valid())return 0;
 }else if(offloaded)r32_ok++;
 uint32_t h=r32_hash;
 for(unsigned i=0;i<job_n;i++){h=hash_word(h,l[i]);h=hash_word(h,r[i]);}
 r32_hash=h;if(job_seq<=128u){r32_prefix_n=job_seq;r32_prefix_hash=h;}
 uint32_t d=plat_ticks24()-t;if(d>r32_join_peak)r32_join_peak=d;
 return 1;
}
void r32_probe(void){
 r32_cpu2_on=plat_cpu2_on();r32_bad=plat_cpu2_bad();r32_why=plat_cpu2_gave_up();
 if(job_seq-last_probe>=512u){r32_stack=plat_cpu2_stack();last_probe=job_seq;}
}
#endif

/* Isolated probe of BOOST R15 local-precise, matched generated source.
 * No complete voice, storage or FX concurrently. No guard CRC in split cost.
 * CPU2 owns private disjoint lanes, immutable control frames, ordered terms.
 * Not the production WEST owner. No allocation, no fallback on non-join. */
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include "west_voice.h"
#define PRECISE_SINE
#define PRECISE_MODAL
#define MODAL_PRECALC
#include "local_math.h"
static const float levels[6]={.38f,.23f,.15f,.11f,.08f,.05f};
#include "modal.inc"
#ifndef R36_HOST
#include "plat.h"
#else
#include <time.h>
#include <stdio.h>
#include <assert.h>
static uint32_t plat_ticks24(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint32_t)((uint64_t)t.tv_sec*24000000u+(uint64_t)t.tv_nsec*24u/1000u);}
static int plat_cpu2_set(int on){(void)on;return 0;}
static int plat_cpu2_on(void){return 1;}
static void plat_cpu2_sync(void){}
static int fakecore;
static unsigned plat_core(void){return (unsigned)fakecore;}
static int plat_cpu2_run(void(*f)(uint32_t),uint32_t arg){fakecore=1;f(arg);fakecore=0;return 1;}
static int plat_cpu2_wait(void){return 0;}
#endif
enum{MAXN=128, CASES=40, RUNS=12, FIELDS=20};
static const unsigned sizes[4]={16,32,64,128};
typedef struct {pair amplitude,current,previous;} lane;
typedef struct {float sustain,brightness,input;uint32_t driven;} control;
/* Job metadata and state are separate from CPU0 lane state and reference.
 * Only worker can modify its lanes/terms between publish and join. */
typedef struct {
 uint32_t generation,n,split,note;
 lane l[5];
 pair term[MAXN][5];
} modal_job;
static modal_job job;
static lane own[5];
static control ctrl[MAXN];
static pair subtotal[MAXN];
static float reference[MAXN];
static west_voice ref;
static unsigned ci,iteration,stage,seq;
static volatile uint32_t complete,worker_ticks,worker_core;
volatile uint32_t r36_rows[CASES][FIELDS];
volatile uint32_t r36_done,r36_error,r36_samples,r36_jobs,r36_state_checks,r36_core2_on,r36_abort,r36_total_callbacks;
static void maxu(volatile uint32_t*p,uint32_t x){if(x>*p)*p=x;}
static uint32_t word(float x){uint32_t v;memcpy(&v,&x,4);return v;}
static lane loadlane(const west_voice*v,unsigned m){
 return(lane){{v->modeAmplitude[m],v->modeAmplitudeLow[m]},{v->modeCurrent[m],v->modeCurrentLow[m]},{v->modePrevious[m],v->modePreviousLow[m]}};
}
static int eqpair(pair a,pair b){return word(a.hi)==word(b.hi)&&word(a.lo)==word(b.lo);}
static int eqlane(lane a,lane b){return eqpair(a.amplitude,b.amplitude)&&eqpair(a.current,b.current)&&eqpair(a.previous,b.previous);}
static pair step(lane*v,unsigned note,unsigned m,control p){
 float floor=p.sustain*levels[m];
 pair amplitude=plus(scalar(floor),times(minus(v->amplitude,scalar(floor)),modal_decay[m]));
 const pair color_base={0.88f,0x1.47ae148p-28f},color_range={0.53f,0x1.eb851ecp-26f};
 pair color=plus(color_base,times(scalar(p.brightness*(int)m),color_range));
 pair y=times(times(color,amplitude),v->current);
 pair next;
 if(p.driven){
  const pair pole_squared={0.990025f,0x1.14e3bce000000p-26f};
  pair response=times(damped_feedback[note][m],v->current);
  pair excitation=times(scalar(p.input),input_drive[note][m]);
  next=plus(minus(response,times(pole_squared,v->previous)),excitation);
 }else next=minus(times(feedback[note][m],v->current),v->previous);
 if(fabsf(next.hi)<1e-20f)next=scalar(0.f);
 v->amplitude=amplitude;v->previous=v->current;v->current=next;
 return y;
}
static void worker(uint32_t generation){
 uint32_t t=plat_ticks24();plat_cpu2_sync();
 if(job.generation!=generation||job.n>MAXN||!job.n||job.split<1||job.split>5||job.note>=128)return;
 for(unsigned i=0;i<job.n;i++)for(unsigned m=job.split;m<6;m++)job.term[i][m-job.split]=step(&job.l[m-job.split],job.note,m,ctrl[i]);
 worker_core=plat_core();worker_ticks=plat_ticks24()-t;plat_cpu2_sync();complete=generation;plat_cpu2_sync();
}
static void error(void){r36_error++;r36_abort=1;}
void probe_init(void){if(plat_cpu2_set(1)!=0)error();}
void probe_step(void){
 if(r36_done||r36_abort)return;
 r36_core2_on=plat_cpu2_on();if(!r36_core2_on)return;
 r36_total_callbacks++;
 unsigned n=sizes[(ci/2)%4],split=ci/8+1,driven=ci%2;
 volatile uint32_t*r=r36_rows[ci];
 r[0]=split;r[1]=n;r[2]=driven;
 uint32_t all=plat_ticks24();
 if(!stage){
  uint32_t t=plat_ticks24();
  if(iteration%4==0){
   unsigned note=36+(ci*11u+iteration*3u)%67u;strike(&ref,(int)note);
   for(unsigned m=0;m<split;m++)own[m]=loadlane(&ref,m);
   for(unsigned m=split;m<6;m++)job.l[m-split]=loadlane(&ref,m);
  }
  for(unsigned i=0;i<n;i++){
   unsigned x=iteration*n+i+ci*193u;
   ctrl[i]=(control){.36f*((x*3u+ci*61u)%201u)/200.f,((x*17u+ci*23u)%997u)/996.f,(float)((int)((x*61u+ci*73u)%32749u)-16374)/16374.f,driven};
  }
  maxu(&r[14],plat_ticks24()-t);
  t=plat_ticks24();
  for(unsigned i=0;i<n;i++)reference[i]=modal(&ref,ctrl[i].sustain,ctrl[i].brightness,ctrl[i].input,ctrl[i].driven!=0);
  uint32_t dt=plat_ticks24()-t;maxu(&r[3],dt);r[5]+=dt;stage=1;
  maxu(&r[15],plat_ticks24()-all);return;
 }
 uint32_t t=plat_ticks24();
 job.generation=++seq;job.n=n;job.split=split;job.note=(unsigned)ref.modalNote;
 complete=0;worker_core=0;worker_ticks=0;
 plat_cpu2_sync();
 if(!plat_cpu2_run(worker,seq)){error();return;}
 uint32_t s=plat_ticks24();maxu(&r[7],s-t);
 for(unsigned i=0;i<n;i++){pair a=scalar(0.f);for(unsigned m=0;m<split;m++)a=plus(a,step(&own[m],job.note,m,ctrl[i]));subtotal[i]=a;}
 uint32_t u=plat_ticks24();maxu(&r[8],u-s);
 if(plat_cpu2_wait()!=0){error();return;} /* no read or reuse on failure */
 plat_cpu2_sync();uint32_t v=plat_ticks24();maxu(&r[9],v-u);
 if(complete!=seq||worker_core!=1u||job.n!=n||job.split!=split||job.note!=(unsigned)ref.modalNote){error();return;}
 maxu(&r[10],worker_ticks);
 /* Ordered reduction; CPU2 terms never pre-summed. Store float result before comparison to separate the scan. */
 static float result[MAXN];
 for(unsigned i=0;i<n;i++){pair a=subtotal[i];for(unsigned m=split;m<6;m++)a=plus(a,job.term[i][m-split]);result[i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}
 uint32_t w=plat_ticks24(),dt=w-t;maxu(&r[4],dt);r[6]+=dt;maxu(&r[11],w-v);
 for(unsigned i=0;i<n;i++)if(word(result[i])!=word(reference[i])){error();return;}
 for(unsigned m=0;m<6;m++){
  if(!eqlane(m<split?own[m]:job.l[m-split],loadlane(&ref,m))){error();return;}
  r36_state_checks++;
 }
 maxu(&r[12],plat_ticks24()-w);maxu(&r[16],plat_ticks24()-all);r[13]++;r36_samples+=n;r36_jobs++;
 r[17]=sizeof job;r[18]=sizeof ctrl+sizeof subtotal+sizeof own+sizeof result+sizeof reference;
 r[19]=sizeof ref;
 stage=0;if(++iteration==RUNS){iteration=0;if(++ci==CASES)r36_done=1;}
}
#ifdef R36_HOST
int main(void){probe_init();while(!r36_done&&!r36_abort)probe_step();assert(r36_done&&r36_error==0&&r36_jobs==CASES*RUNS);printf("Host compensated exact %u floats, %u lane-state checks, %u jobs (sequential fake core; no timing claim)\n",r36_samples,r36_state_checks,r36_jobs);}
#endif

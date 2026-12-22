/* R37 Garage transaction probe; not production WEST. Exact R36 lane arithmetic. */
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
#ifndef R37_HOST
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
static int plat_cpu2_busy(void){return 0;}
#endif

enum {R37_BLOCK=279,R37_CHUNK=64,R37_RUNS=96};
typedef struct {pair amplitude,current,previous;} lane;
typedef struct {float sustain,brightness,input;uint32_t driven;} control;
typedef struct {uint32_t gen,n,note,offset,in_crc,prev_crc;} r37_meta;
typedef struct {r37_meta m;control c[R37_CHUNK];lane l[3];pair term[R37_CHUNK][3];uint32_t seal;volatile uint32_t complete,core;} r37_job;
static r37_job r37_slot;
static lane committed[6],working[6];
static control controls[R37_BLOCK];
static pair subtotal[R37_CHUNK];
static float pending[R37_BLOCK],published[R37_BLOCK];
static unsigned serial,quarantine,disabled;
static uint32_t generation;
static west_voice oracle;
volatile uint32_t r37_done,r37_error,r37_blocks,r37_samples,r37_states,r37_jobs,r37_replays,r37_refused,r37_quarantine,r37_serial,r37_worker_peak,r37_guard_peak,r37_full_peak,r37_serial_peak,r37_dual_peak,r37_fault_peak,r37_fault_mask,r37_hash=2166136261u,r37_state_hash=2166136261u,r37_late,r37_slot_bytes=sizeof(r37_job),r37_buffer_bytes=sizeof(committed)+sizeof(working)+sizeof(controls)+sizeof(subtotal)+sizeof(pending)+sizeof(published);
static uint32_t r37_T4[4][256];
static void r37_crc_init(void){
 for(unsigned i=0;i<256;i++){uint32_t c=i;for(unsigned k=0;k<8;k++)c=(c>>1)^(0x82f63b78u & (0u-(c&1u)));r37_T4[0][i]=c;}
 for(unsigned k=1;k<4;k++)for(unsigned i=0;i<256;i++){uint32_t c=r37_T4[k-1][i];r37_T4[k][i]=(c>>8)^r37_T4[0][c&255u];}
}
static inline uint32_t r37_crc_step4(uint32_t c,uint32_t w){
 uint32_t x=c^w;
 return r37_T4[3][x&255u]^r37_T4[2][(x>>8)&255u]^r37_T4[1][(x>>16)&255u]^r37_T4[0][x>>24];
}
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
static inline uint32_t r37_crc_word(const unsigned char*b){uint32_t w;__builtin_memcpy(&w,__builtin_assume_aligned(b,4),4);return w;}
#endif
static uint32_t r37_crc(uint32_t c,const void*p,size_t n){
 const unsigned char*b=p;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 /* Consume the prefix once; the remaining r37_crc_word loop is proven aligned.
    memcpy instead of pointer type-punning. No overread. */
 while(n&&((uintptr_t)b&3u)){c=(c>>8)^r37_T4[0][(c^*b++)&255u];n--;}
 while(n>=16){c=r37_crc_step4(c,r37_crc_word(b));c=r37_crc_step4(c,r37_crc_word(b+4));c=r37_crc_step4(c,r37_crc_word(b+8));c=r37_crc_step4(c,r37_crc_word(b+12));b+=16;n-=16;}
 while(n>=4){c=r37_crc_step4(c,r37_crc_word(b));b+=4;n-=4;}
#else
 while(n>=4){uint32_t w=(uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;c=r37_crc_step4(c,w);b+=4;n-=4;}
#endif
 while(n--){c=(c>>8)^r37_T4[0][(c^*b++)&255u];}return c;
}
static uint32_t r37_sum(const void*p,size_t n){return ~r37_crc(~0u,p,n);}
static uint32_t r37_word(float x){uint32_t v;memcpy(&v,&x,4);return v;}
static lane r37_loadlane(const west_voice*v,unsigned m){
 return(lane){{v->modeAmplitude[m],v->modeAmplitudeLow[m]},{v->modeCurrent[m],v->modeCurrentLow[m]},{v->modePrevious[m],v->modePreviousLow[m]}};
}
static int r37_eqpair(pair a,pair b){return r37_word(a.hi)==r37_word(b.hi)&&r37_word(a.lo)==r37_word(b.lo);}
static int r37_eqlane(lane a,lane b){return r37_eqpair(a.amplitude,b.amplitude)&&r37_eqpair(a.current,b.current)&&r37_eqpair(a.previous,b.previous);}
static pair r37_step(lane*v,unsigned note,unsigned m,control p){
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
static unsigned r37_valid(const r37_meta*m){
 return m->gen&&m->n&&m->n<=R37_CHUNK&&m->note<128u&&m->offset<=R37_BLOCK-m->n;
}
static uint32_t r37_seal(const r37_job*j,unsigned n){
 uint32_t c=r37_crc(~0u,&j->m,sizeof j->m);
 c=r37_crc(c,j->l,sizeof j->l);c=r37_crc(c,j->term,n*sizeof j->term[0]);return ~c;
}
static unsigned r37_finite(const void*p,unsigned bytes){
 const unsigned char*b=p;
 for(unsigned i=0;i<bytes;i+=4){uint32_t v;memcpy(&v,b+i,4);if((v&0x7f800000u)==0x7f800000u)return 0;}return 1;
}
static void r37_worker(uint32_t token){
 uint32_t t=plat_ticks24();plat_cpu2_sync();
 r37_job*j=&r37_slot;
 if(!r37_valid(&j->m)||j->m.gen!=token||r37_sum(j->c,j->m.n*sizeof(control))!=j->m.in_crc||r37_sum(j->l,sizeof j->l)!=j->m.prev_crc)return;
 for(unsigned i=0;i<j->m.n;i++)for(unsigned m=3;m<6;m++)j->term[i][m-3]=r37_step(&j->l[m-3],j->m.note,m,j->c[i]);
 j->seal=r37_seal(j,j->m.n);j->core=plat_core();
 uint32_t d=plat_ticks24()-t;if(d>r37_worker_peak)r37_worker_peak=d;
 plat_cpu2_sync();j->complete=token;plat_cpu2_sync();
}
static unsigned r37_check(r37_meta m){
 r37_job*j=&r37_slot;
 if(j->complete!=m.gen||j->core!=1u||memcmp(&m,&j->m,sizeof m))return 0;
 return r37_sum(j->c,m.n*sizeof(control))==m.in_crc&&j->seal==r37_seal(j,m.n)&&r37_finite(j->l,sizeof j->l)&&r37_finite(j->term,m.n*sizeof j->term[0]);
}
static void r37_reduce_local(unsigned note,unsigned offset,unsigned n){
 for(unsigned i=0;i<n;i++){pair a=subtotal[i];for(unsigned m=3;m<6;m++)a=plus(a,r37_step(&working[m],note,m,controls[offset+i]));pending[offset+i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}
}
/* Diagnostic policy: no replay without explicit remaining budget and idle/join.
 * No assumed WCET: replay_bound is a hypothetical caller-provided bound, NOT a qualified target guarantee.
 * A timeout/quarantine never reads or writes worker memory again. Whole-block publication atomic in caller domain. */
static int r37_process(unsigned note,unsigned frames,unsigned fault,uint32_t budget,uint32_t replay_bound){
 if(quarantine||!frames||frames>R37_BLOCK||note>=128||generation>UINT32_MAX-5)return 0;
 uint32_t begin=plat_ticks24();
 memcpy(working,committed,sizeof working);
 for(unsigned off=0;off<frames;off+=R37_CHUNK){
  unsigned n=frames-off<R37_CHUNK?frames-off:R37_CHUNK;
  int use2=!serial&&!disabled&&plat_cpu2_on()&&!plat_cpu2_busy()&&fault!=6;
  r37_meta m={0};
  uint32_t t=plat_ticks24();
  if(use2){
   m=(r37_meta){++generation,n,note,off,r37_sum(controls+off,n*sizeof(control)),r37_sum(working+3,3*sizeof(lane))};
   r37_slot.m=m;memcpy(r37_slot.c,controls+off,n*sizeof(control));memcpy(r37_slot.l,working+3,3*sizeof(lane));
   r37_slot.complete=r37_slot.core=r37_slot.seal=0;
   if(fault==1&&off==0)r37_slot.c[0].driven^=1u;
   if(fault==2&&off==0)r37_slot.l[0].current.lo=-r37_slot.l[0].current.lo+0.125f;
   plat_cpu2_sync();
   use2=plat_cpu2_run(r37_worker,m.gen);
  }
  for(unsigned i=0;i<n;i++){pair a=scalar(0.f);for(unsigned mode=0;mode<3;mode++)a=plus(a,r37_step(&working[mode],note,mode,controls[off+i]));subtotal[i]=a;}
  if(!use2){r37_reduce_local(note,off,n);r37_serial++;}
  else{
   int joined=plat_cpu2_wait()==0;
   if(fault==5&&off==0)joined=0; /* injected absence of ownership AFTER real join, not physical timeout */
   if(!joined){quarantine=1;r37_quarantine++;r37_refused++;return 0;}
   plat_cpu2_sync();r37_jobs++;
   if(fault==3&&off==0)r37_slot.term[0][0].hi+=0.125f;
   if(fault==4&&off==0)r37_slot.complete^=1u;
   if(fault==7&&off==0)r37_slot.l[0].amplitude.hi+=0.125f;
   if(fault==8&&off==0)r37_slot.m.note=128u;
   if(!r37_check(m)){
    disabled=1;uint32_t elapsed=plat_ticks24()-begin;
    if(!replay_bound||elapsed>=budget||replay_bound>budget-elapsed){r37_refused++;return 0;}
    r37_reduce_local(note,off,n);r37_replays++;
   }else{
    memcpy(working+3,r37_slot.l,3*sizeof(lane));
    for(unsigned i=0;i<n;i++){pair a=subtotal[i];for(unsigned mode=3;mode<6;mode++)a=plus(a,r37_slot.term[i][mode-3]);pending[off+i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}
   }
  }
  uint32_t d=plat_ticks24()-t;if(d>r37_guard_peak)r37_guard_peak=d;
 }
 uint32_t elapsed=plat_ticks24()-begin;
 if(elapsed>budget){r37_late++;r37_refused++;return 0;}
 memcpy(committed,working,sizeof committed);memcpy(published,pending,frames*sizeof(float));
 uint32_t d=plat_ticks24()-begin;
 if(d>r37_full_peak)r37_full_peak=d;
 if(fault){if(d>r37_fault_peak)r37_fault_peak=d;}else if(serial){if(d>r37_serial_peak)r37_serial_peak=d;}else if(!disabled&&d>r37_dual_peak)r37_dual_peak=d;
 return 1;
}
static unsigned r37_note(unsigned block){return 36+((block/4)*11u)%67u;}
static void r37_controls(unsigned block,unsigned frames,unsigned driven){
 for(unsigned i=0;i<frames;i++){unsigned x=block*R37_BLOCK+i+4u*193u;controls[i]=(control){.36f*((x*3u+244u)%201u)/200.f,((x*17u+92u)%997u)/996.f,(float)((int)((x*61u+292u)%32749u)-16374)/16374.f,driven};}
}
static void r37_strike(unsigned note){strike(&oracle,(int)note);for(unsigned m=0;m<6;m++)committed[m]=r37_loadlane(&oracle,m);}
static uint32_t r37_fnv(uint32_t hash,const void*p,unsigned n){const unsigned char*b=p;while(n--)hash=(hash^*b++)*16777619u;return hash;}
static void r37_hash_block(unsigned n){r37_hash=r37_fnv(r37_hash,published,n*sizeof(float));r37_state_hash=r37_fnv(r37_state_hash,committed,sizeof committed);}
static unsigned iteration;
void probe_init(void){
 r37_crc_init();if(plat_cpu2_set(1)!=0)r37_error=1;
}
void probe_step(void){
 if(r37_done||r37_error||!plat_cpu2_on())return;
 unsigned b=iteration,note=r37_note(b),driven=(b/24)%2;
 unsigned fault=0,expect=1;uint32_t budget=139264u,replay=80000;
 if(b>=48&&b<56){fault=b-47;if(fault==5)fault=0;/* timeout last */}
 if(b==56){fault=3;replay=0;expect=0;}
 if(b==57){fault=3;budget=0;expect=0;}
 if(b==95){fault=5;expect=0;}
 if(b%4==0)r37_strike(note);
 r37_controls(b,R37_BLOCK,driven);
 serial=(b<48&&((b/4)%2)==0);
 /* After a join fault, reset offload only here in isolated fault harness,
    with actual join known; product does not auto-reactivate. */
 disabled=0;
 lane before[6];memcpy(before,committed,sizeof before);
 uint32_t prev=r37_fnv(2166136261u,published,sizeof published);
 int accepted=r37_process(note,R37_BLOCK,fault,budget,replay);
 if(accepted!=expect){r37_error++;return;}
 if(!accepted){
  if(memcmp(before,committed,sizeof before)||prev!=r37_fnv(2166136261u,published,sizeof published)){r37_error++;return;}
  if(fault==5){if(!quarantine||r37_process(note,R37_BLOCK,0,139264u,80000u)){r37_error++;return;}}
  else { /* recover oracle alignment in the isolated test after explicit refusal; no product fallback */
   disabled=1;if(!r37_process(note,R37_BLOCK,0,139264u,80000u)){r37_error++;return;}
  }
 }
 if(accepted||fault!=5){
  for(unsigned i=0;i<R37_BLOCK;i++){float y=modal(&oracle,controls[i].sustain,controls[i].brightness,controls[i].input,controls[i].driven!=0);if(r37_word(y)!=r37_word(published[i])){r37_error++;return;}r37_samples++;}
  for(unsigned m=0;m<6;m++){if(!r37_eqlane(committed[m],r37_loadlane(&oracle,m))){r37_error++;return;}r37_states++;}
  r37_hash_block(R37_BLOCK);r37_blocks++;
 }
 if(fault)r37_fault_mask|=1u<<fault;
 if(++iteration==R37_RUNS)r37_done=1;
}
#ifdef R37_HOST
int main(void){probe_init();while(!r37_done&&!r37_error)probe_step();assert(r37_done&&!r37_error&&r37_blocks==95&&r37_samples==95*279&&r37_states==95*6&&r37_quarantine==1&&r37_refused==3&&r37_fault_mask==510);printf("R37 exact %u floats, %u states; jobs %u, replays %u, refused %u, quarantine %u, mask %u; host sequential fake CPU2\n",r37_samples,r37_states,r37_jobs,r37_replays,r37_refused,r37_quarantine,r37_fault_mask);}
#endif
#ifdef R37_JOINT
/* Joint witness intentionally DOES NOT mix into DRY REC. Tests resource contention.
 * Compare exact FNV of full sequence on matched serial and dual rows.
 * No product deadline or replays: run to measure, outer callback checks actual deadline.
 * At most one job: run only AFTER R35 FX join. */
#ifndef R37_FRAMES
#define R37_FRAMES 279
#endif
#ifndef R37_SERIAL
#define R37_SERIAL 0
#endif
void r37_joint_init(void){r37_crc_init();serial=R37_SERIAL;}
int r37_joint_step(unsigned b){
 if(quarantine||plat_cpu2_busy()){r37_error++;return 0;}
 unsigned note=r37_note(b);
 if(b%4==0)r37_strike(note);
 r37_controls(b,R37_FRAMES,(b/12)%2);
 if(!r37_process(note,R37_FRAMES,0,UINT32_MAX,0)){r37_error++;return 0;}
 r37_hash_block(R37_FRAMES);r37_blocks++;r37_samples+=R37_FRAMES;return 1;
}
#endif

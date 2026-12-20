/* Garage mono 48k PCM16 -> Q23 diagnostic, not WEST renderer or music owner. */
#include "bridge.h"
#include "queue.h"
#include "plat.h"
#ifndef R14_FAST
#define R14_FAST 0
#endif
#ifndef R14_QUANTUM
#define R14_QUANTUM 128u
#endif
#ifndef R14_TARGET
#define R14_TARGET 768u
#endif
#ifndef R14_LIMIT
#define R14_LIMIT 0u
#endif
#ifndef R14_FAULT
#define R14_FAULT 0u
#endif
#if R14_QUANTUM==0 || R14_QUANTUM>256 || R14_TARGET>R14_CAP || R14_TARGET<256
#error invalid profile
#endif
#if R14_FAST
#include "cadence_fast.h"
typedef r14_fast_src src_t;
#define reset r14_fast_reset
#define required r14_fast_required
#define process r14_fast_process
#else
#include "cadence.h"
typedef west_r30_src src_t;
#define reset west_r30_src_reset
#define required west_r30_src_required
#define process west_r30_src_process
#endif
static src_t src;
static r14_queue fifo PLAT_POOL;
static int16_t source48[279];
static int32_t staging[R14_QUANTUM],output44[256];
static volatile uint32_t r14_src_in,r14_made,r14_used,r14_src_clips,r14_src_hash=2166136261u;
static volatile uint32_t r14_peak,r14_worker_calls,r14_consume_peak,r14_min=UINT32_MAX,r14_max,r14_bad,r14_under,r14_sticky,r14_fault_hits,r14_queue_bytes,r14_state_bytes,r14_skip;
static volatile uint32_t r14_active;
void r14_init(void){
 reset(&src);r14_q_init(&fifo,0);r14_queue_bytes=sizeof fifo;r14_state_bytes=sizeof src;
}
int r14_ready(void){return r14_q_used(&fifo)>=R14_TARGET;}
/* Runs only on CPU0 background, never between ISR entry and return;
 * producer not blocked by fixture's storage-only artificial blackout. */
int r14_service(void){
 if(r14_sticky)return 0;
 if(R14_FAULT&&r14_active&&plat_ms()>=3000u&&plat_ms()<3100u){r14_fault_hits++;return 0;}
 unsigned used=r14_q_used(&fifo);
 if(used>R14_CAP){r14_bad++;r14_sticky=1;return 0;}
 if(used>=R14_TARGET){r14_skip++;return 0;}
 unsigned n=R14_TARGET-used;
 if(n>R14_QUANTUM)n=R14_QUANTUM;
 if(R14_LIMIT){
  if(r14_made>=R14_LIMIT)return 0;
  unsigned remain=R14_LIMIT-r14_made;if(n>remain)n=remain;
 }
 if(!n)return 0;
 uint32_t t=plat_ticks24();
 unsigned ni=required(&src,n);
 if(!ni||ni>279){r14_bad++;r14_sticky=1;return 0;}
 unsigned phase=r14_src_in%96u;
 for(unsigned i=0;i<ni;i++){source48[i]=(int16_t)(phase*400-19000);if(++phase==96)phase=0;}
 if(!process(&src,source48,ni,staging,n)||!r14_q_write(&fifo,staging,n)){r14_bad++;r14_sticky=1;return 0;}
 r14_src_in+=ni;r14_made+=n;r14_src_clips=src.clips;
 unsigned u=r14_q_used(&fifo);if(u>r14_max)r14_max=u;
 uint32_t e=plat_ticks24()-t;if(e>r14_peak)r14_peak=e;r14_worker_calls++;return 1;
}
int r14_consume(unsigned n){
 r14_active=1;
 if(r14_sticky)return 0;
 uint32_t t=plat_ticks24();unsigned u=r14_q_used(&fifo);
 if(u<r14_min)r14_min=u;
 if(n!=256||!r14_q_read(&fifo,output44,n)){r14_under++;r14_sticky=1;return 0;}
 uint32_t h=r14_src_hash;
 for(unsigned i=0;i<n;i++)h=(h^(uint32_t)output44[i])*16777619u;
 r14_src_hash=h;r14_used+=n;
 uint32_t e=plat_ticks24()-t;if(e>r14_consume_peak)r14_consume_peak=e;
 return 1;
}

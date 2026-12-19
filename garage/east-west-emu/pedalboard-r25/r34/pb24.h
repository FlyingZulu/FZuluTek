#ifndef PB24_GARAGE_H
#define PB24_GARAGE_H
/* R34 isolated ports of R33 host-source. Not a runtime ABI or mapping. */
#include <stdint.h>
#include <stddef.h>
#ifndef PB_REAL
#define PB_REAL double
#endif
typedef PB_REAL pr;
enum { PB_OD,PB_RAT,PB_FUZZ,PB_MOJO,PB_CHORUS,PB_FLANGER,PB_TREM,PB_PAN,
 PB_BBD,PB_TEMPO,PB_PING,PB_PLATE,PB_BLACK,PB_GATE,PB_SHIM,PB_DECI,PB_CRUSH,
 PB_TAPE,PB_RETOUR,PB_FEED,PB_MATIERE,PB_MULTI,PB_ESPACE,PB_PULSE,PB_COUNT };
typedef struct {
 unsigned type,rate,count,mode,shimmer; /* shimmer: 0 legacy, 1 resonances, 2 external ratio replay only */
 pr value[4]; /* exactly donor array order 0..100; not graphical knob IDs */
 pr bpm;
 unsigned spring, long_bbd, mic, head, fbhead, drive, shape;
} pb_config;
typedef struct {float *data;uint32_t len,at;} pb_line;
typedef struct {pr prev,bass,old,dc,lp1,lp2,held;unsigned counter;} drive_state;
typedef struct {pr x1,x2,y1,y2;} reson_state;
typedef struct {
 pr env,phase,smooth,held,wet,dc,lp,bp,clock,dampstate;
 pr states[4],prev[4];
 uint32_t seed;
} mono_state;
typedef struct {
 pb_config p;
 pr a,b,c,d,k4, mix,coef[16];
 pb_line lines[14]; unsigned line_count;
 uint64_t pos;uint32_t cycle;pr phase;
 union {
  drive_state drive[2];
  struct {pr lp[2],bass[2];} echo;
  struct {pr damping[4],env,gate,shifted,phase;reson_state reson[3];pr coeff[3][4];} rev;
  mono_state mono[2];
 } s;
} pb24;
/* Fixed settings from the source constructor. No hidden settings/reset policy.
   Pool size is actual used line data; no dynamic allocation in process.
   External ratio per sample is required only for replay of Shimmer B. */
size_t pb24_bytes(const pb_config*);
int pb24_init(pb24*,const pb_config*,void *pool,size_t bytes);
int pb24_process(pb24*,const float*,const float*,float*,float*,const pr *ratio,size_t);
#endif

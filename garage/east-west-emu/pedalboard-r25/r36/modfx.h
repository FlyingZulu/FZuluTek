#ifndef R36_MODFX_H
#define R36_MODFX_H
#include <stdint.h>
#include <stddef.h>
/* Standalone Garage candidates, not a runtime ABI, no allocated history. */
typedef struct {
 float ap[2][6],last[2],a[2],delta[2];
 float depth,regen,mix;
 uint32_t phase,inc,rate;
 unsigned stages,tick;
} r36_phaser;
typedef struct {
 float s,c,ds,dc,ss,cs,mix;
 unsigned tick;
} r36_ring;
int r36_phaser_init(r36_phaser*,unsigned rate,unsigned stages,float hz,float depth,float regen,float mix);
void r36_phaser_process(r36_phaser*,const float*,const float*,float*,float*,size_t);
int r36_ring_init(r36_ring*,unsigned rate,float hz,float fine_semitones,float spread,float mix);
void r36_ring_process(r36_ring*,const float*,const float*,float*,float*,size_t);
#endif

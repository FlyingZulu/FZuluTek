#ifndef R14_CADENCE_FAST_H
#define R14_CADENCE_FAST_H
#include <stdint.h>
/* Candidate, same coefficient table and exact R30 integer-domain arithmetic.
 * Duplicated history avoids wrap tests in FIR. No change to R30 API/owner. */
typedef struct { int16_t history[160]; uint16_t head,phase,need; uint32_t clips; } r14_fast_src;
void r14_fast_reset(r14_fast_src *s);
unsigned r14_fast_required(const r14_fast_src *s,unsigned outputs);
int r14_fast_process(r14_fast_src *s,const int16_t *in,unsigned ni,int32_t *out,unsigned no);
#endif

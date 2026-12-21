#ifndef R33_GUARD_H
#define R33_GUARD_H
#include <stdint.h>
#include <stddef.h>
#include "pb24.h"
#include "modfx.h"
enum { R33_N=256 };
/* No pool pointers may be live. Local ABI only; not a serialization format. */
typedef struct { pb24 multi,pulse; r36_ring ring; } r33_state;
typedef struct { uint32_t seq, nin, input_crc, prior_crc; r33_state state; uint8_t pcm[4*R33_N]; float l[R33_N],r[R33_N]; uint32_t seal, complete; } r33_job;
typedef struct { r33_state committed; r33_job job; uint32_t next, expected_input, expected_prior, expected_n; unsigned armed,healthy,record_ok,quarantined; } r33_guard;
enum { R33_ACCEPT=1,R33_REPLAY=2,R33_REFUSE=0 };
int r33_can_offload(const r33_guard*);
int r33_replay_fits(uint32_t elapsed,uint32_t deadline,uint32_t replay_bound,uint32_t reserve);
int r33_init(r33_guard*);
int r33_submit(r33_guard*,const uint8_t*,unsigned);
int r33_render(r33_job*);
uint32_t r33_seal(const r33_job*);
int r33_join(r33_guard*,const uint8_t*,unsigned,int joined,int replay_budget,float*,float*);
#endif

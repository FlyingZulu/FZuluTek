#ifndef ZS_PRESSURE_H
#define ZS_PRESSURE_H
#include <stdint.h>
/* Pure, allocation-free candidate. Read from own SPSC view only.
 * Headroom in complete frames, after reserving the pending callback.
 * Invalid data is represented separately, never mistaken for ample margin. */
typedef struct { uint32_t frames; uint32_t valid; } zp_margin;
enum { ZP_OK=0, ZP_WARN=1, ZP_CRIT=2, ZP_INVALID=3 };
static inline zp_margin zp_bytes(uint32_t cap,uint32_t used,unsigned ch,uint32_t pending,int capture){
    if(!cap||used>cap||(ch!=1&&ch!=2)||cap%(ch*2u)||used%(ch*2u))return (zp_margin){0,0};
    uint32_t frames=(capture?cap-used:used)>>(ch==1?1:2);
    return (zp_margin){frames>pending?frames-pending:0,1};
}
/* Recorder producer sees its own offset and acquire-loaded consumer tail.
 * Do not read offset from writer/UI thread. Offset includes unpublished data.
 * Restrict operands to the actual relay geometry (8 x 8192 frames). */
static inline zp_margin zp_chunks(uint32_t queued,uint32_t offset,uint32_t pending){
    if(queued>8||offset>=8192||(queued==8&&offset))return (zp_margin){0,0};
    uint32_t frames=(8u-queued)*8192u-offset;
    return (zp_margin){frames>pending?frames-pending:0,1};
}
static inline unsigned zp_level(zp_margin p,uint32_t warn,uint32_t critical){
    if(!p.valid||critical>warn)return ZP_INVALID;
    if(p.frames<=critical)return ZP_CRIT;
    if(p.frames<=warn)return ZP_WARN;
    return ZP_OK;
}
#endif

/* Zulu Garage - common FING/THUMB trajectory generator v0.1.
 * Candidate host API; no audio, routing, D Probi, or hardware dependency.
 * Values 0..65535. Caller owns state/preview and commits through editor undo.
 */
#ifndef ZULU_MACRO_RND_H
#define ZULU_MACRO_RND_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { ZR_FLUID, ZR_STEP, ZR_MIX, ZR_CHAOS };
enum { ZR_LEAN, ZR_SLOW, ZR_FAST, ZR_STEPS, ZR_BELL, ZR_TRIG, ZR_LAG };
static inline uint32_t zr_rand(uint32_t *s) {
    uint32_t x=*s;
    if (!x) x=0x6d2b79f5u;
    x^=x<<13; x^=x>>17; x^=x<<5; return *s=x;
}
static inline uint16_t zr_mul(uint16_t a,uint16_t b) {
    return (uint16_t)(((uint32_t)a*b+32767u)/65535u);
}
static inline uint16_t zr_lerp(uint16_t a,uint16_t b,uint16_t t) {
    return (uint16_t)(((uint32_t)a*(65535u-t)+(uint32_t)b*t+32767u)/65535u);
}
static inline uint16_t zr_shape(unsigned shape,uint16_t t) {
    switch(shape) {
    case ZR_SLOW: return zr_mul(t,t);
    case ZR_FAST: return (uint16_t)(65535u-zr_mul(65535u-t,65535u-t));
    case ZR_STEPS: return t < 32768u ? 0 : 65535u;
    case ZR_BELL: { uint16_t q=(uint16_t)(t<32768u?2u*t:2u*(65535u-t)); return zr_mul(q,q); }
    case ZR_TRIG: return t<16384u?65535u:0;
    case ZR_LAG: { uint16_t q=zr_mul(t,t); return zr_lerp(q,(uint16_t)(65535u-zr_mul(65535u-t,65535u-t)),t); }
    default: return t;
    }
}
/* 1..6 rows, 1..64 positions, contiguous row-major. [first,first+count).
 * Preview must be a separate, non-overlapping allocation of rows*positions
 * uint16_t values. Return 0 on invalid args, no writes. Same seed reproduces
 * values; row streams do not depend on other selected rows.
 */
static inline int zr_generate(const uint16_t *src,uint16_t *preview,
    unsigned rows,unsigned positions,unsigned mask,unsigned first,unsigned count,
    unsigned family,int invert,uint32_t seed) {
    if(!src||!preview||src==preview||rows<1||rows>6||positions<1||positions>64||
       !mask||(mask>>rows)||first>=positions||!count||count>positions-first||
       family>ZR_CHAOS||(invert!=0&&invert!=1)) return 0;
    memcpy(preview,src,rows*positions*sizeof(*src));
    for(unsigned row=0;row<rows;row++) {
        if(!(mask&(1u<<row))) continue;
        uint32_t rng=seed^(0x9e3779b9u*(row+1u));
        unsigned pos=0;
        uint16_t a=(uint16_t)(zr_rand(&rng)>>16);
        while(pos<count) {
            unsigned n=1,shape=ZR_LEAN;
            uint16_t b=(uint16_t)(zr_rand(&rng)>>16);
            if(family==ZR_FLUID) { n=4u+zr_rand(&rng)%9u; shape=ZR_LAG; }
            if(family==ZR_STEP) { n=2u+zr_rand(&rng)%7u; }
            if(family==ZR_MIX) { n=3u+zr_rand(&rng)%9u; shape=zr_rand(&rng)%7u; }
            if(n>count-pos) n=count-pos;
            for(unsigned i=0;i<n;i++) {
                uint16_t t=n>1?(uint16_t)(i*65535u/(n-1u)):65535u;
                uint16_t y=(family==ZR_STEP||family==ZR_CHAOS)?b:
                    zr_lerp(a,b,zr_shape(shape,t));
                preview[row*positions+first+pos+i]=invert?(uint16_t)(65535u-y):y;
            }
            pos+=n;
            a=preview[row*positions+first+pos-1u];
            if(invert) a=(uint16_t)(65535u-a);
        }
    }
    return 1;
}
#endif

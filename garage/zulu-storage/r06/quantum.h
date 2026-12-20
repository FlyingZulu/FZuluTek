/* BOOST R06 isolated candidate, not linked to R04 or any engine.
 * Worker-only, pure calculations. Caller owns FatFs geometry certification.
 * 0 means no aligned operation eligible, never automatic fallback/admission.
 * No I/O, allocation, or lock. C99; no compiler available at authoring.
 */
#ifndef ZS_R06_QUANTUM_H
#define ZS_R06_QUANTUM_H
#include <stdint.h>
enum { ZS_R06_PAGE=4096, ZS_R06_SECTOR=512 };
static inline int zs_r06_geo(uint32_t cluster) {
    return cluster>=512u && cluster<=32768u && !(cluster&(cluster-1u));
}
static inline uint32_t zs_r06_quantum(uint32_t offset,uint32_t remaining,
                                     uint32_t cluster,uint32_t frame) {
    if(!zs_r06_geo(cluster) || (frame!=2u && frame!=4u) ||
       offset%ZS_R06_SECTOR || !remaining || remaining%frame) return 0;
    uint32_t n=cluster-offset%cluster;
    if(n>ZS_R06_PAGE) n=ZS_R06_PAGE;
    if(n>remaining) n=remaining;
    return n%frame?0:n;
}
/* Aligned mode is optional: ordinary 44-byte WAV and odd-sector payload
 * remain on the existing R04 path, separately qualified, never rewritten.
 * A read plan is valid only for a complete quantum of room. */
static inline uint32_t zs_r06_read_plan(uint32_t start,uint32_t size,
        uint32_t pos,uint32_t cluster,uint32_t frame,uint32_t room) {
    if(start%512u || size%512u || pos>=size || pos>UINT32_MAX-start ||
       size>UINT32_MAX-start || pos%512u) return 0;
    uint32_t n=zs_r06_quantum(start+pos,size-pos,cluster,frame);
    return n<=room?n:0;
}
/* Capture must wait for entire planned quantum during PLAY.
 * The final arbitrary tail belongs to the existing STOP/finalization path.
 * Header + payload is checked before addition, no fixed reservation policy. */
static inline uint32_t zs_r06_write_plan(uint32_t header,uint32_t written,
        uint32_t cluster,uint32_t frame,uint32_t available) {
    if(header%512u || written%512u || written>UINT32_MAX-header ||
       (frame!=2u && frame!=4u)) return 0;
    uint32_t offset=header+written;
    uint32_t left=(UINT32_MAX-offset);
    left-=left%frame;
    uint32_t n=zs_r06_quantum(offset,left,cluster,frame);
    if(n%512u) return 0; /* no partial sector during PLAY */
    return n<=available?n:0;
}
#endif

#ifndef ZULU_BOOST_SAFE_H
#define ZULU_BOOST_SAFE_H
#include "boost.h"

/* Candidate only: audio owner exclusively controls local state.
 * Worker signals a sticky media fault; reset only when both sides quiescent.
 * 64 frames (~1.33 ms at 48 kHz), 4096 bytes prefill are test settings.
 * Underflow pauses source position; transport policy is not decided here. */
enum { ZS_FADE = 64, ZS_PREFILL = ZB_PAGE };
typedef struct {
    zb_reader *reader;
    _Atomic unsigned fault;
    int32_t last[2], anchor[2];
    unsigned down, up, waiting;
} zs_voice;
int zs_init(zs_voice *v, zb_reader *r);
void zs_media_fault(zs_voice *v);
int zs_render(zs_voice *v, void *pcm, uint32_t frames);
#endif

/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ZULU_PCM_SOURCE_H
#define ZULU_PCM_SOURCE_H
#include "zulu_pcm.h"
#include "west_voice.h"
enum { ZULU_CAPTURE, ZULU_CYCLE, ZULU_GRAIN };
/* Stable descriptors; no allocation or per-voice PCM copy. Resolve on control thread. */
const west_sample *zulu_sample_select(const char *id,unsigned kind);
int16_t zulu_sample_frame(const west_sample *s,unsigned frame);
void zulu_sample_begin(west_grain *g,const west_sample *s,float pos);
void zulu_sample_window(west_grain *g,float pos,float fraction);
float zulu_sample_play(west_grain *g,bool direct,bool reverse,float pitch,float pos,int len,float spread,float mix);
#endif

/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef EAST_PCM_H
#define EAST_PCM_H
#include "atek_voice.h"
#include "pcm_source.h"
#define EAST_PCM_BLOCK 128
typedef struct { west_grain player; const west_sample *selected; int key; bool reverse; } east_pcm_slot;
typedef struct { at_voice_t voice; east_pcm_slot osc[2]; } east_pcm_voice;
void east_pcm_init(east_pcm_voice *v);
bool east_pcm_select(east_pcm_voice *v,unsigned slot,const char *id,unsigned kind);
void east_pcm_render(east_pcm_voice *v,float out[EAST_PCM_BLOCK],int note,float osc2_cents,float fm_depth,
                     float position,int grain_length,float spread,float mix,float window);
#endif

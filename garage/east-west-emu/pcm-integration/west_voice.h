/* SPDX-License-Identifier: GPL-3.0-or-later
 * WEST 0021 Java donor bdcdda80c76409e88b4e7ea0bba4d4166d82813a.
 * Comparison port, not FM-1 production: double precision intentionally retained. */
#ifndef WEST_VOICE_H
#define WEST_VOICE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
enum { WEST_FOLD, WEST_MODAL, WEST_FM, WEST_GRANULAR };
enum { WEST_LPG, WEST_HPG, WEST_BPG };
/* Legacy capture descriptors remain valid with zero-initialized bank_kind. */
typedef struct { const int16_t *pcm; int frames, rate; unsigned bank_kind, bank_id; } west_sample;
typedef struct { float attack, decay, level, releaseStart; bool wasGated; } west_envelope;
typedef struct { float heads[4]; int age[4]; const west_sample *capture; float playhead, edgeScale, mix; int windowStart,windowEnd,untilGrain,next; uint32_t random; } west_grain;
typedef struct {
    int note,mode,gateMode,compression,grainMs,releaseControl;
    float amount,decaySeconds,harmonics,fmRatio,fmDepth,fmMix,attackMs,grainPosition,grainSpread,grainMix,grainWindow,lpg;
    bool percussive,directCarrier,directModulator,reverseCarrier,reverseModulator;
    const west_sample *captured,*fmCapture;
    const float *eastSource;
} west_params;
typedef struct {
    double modeCurrent[6],modePrevious[6],modeFeedback[6],modeDecay[6],modeDrive[6],modeAmplitude[6];
    west_grain granular,modulatorGrains;
    int lastNote,lastMode;
    bool lastEastModulator,lastPcmCarrier,lastPcmModulator,lastReverseCarrier,lastReverseModulator;
    double phase,modulatorPhase,increment;
    west_envelope envelope;
    float lpgAmount,level,low,highPassLow,highPassMix,bandLow,bandBase,bandPassMix,strikeMix,compressorEnvelope,compressorMix,fold,overtone,fmAmount,fmBalance,sourceLevel,modalAttack,compressionGain,transitionFade,transitionFrom,lastSignal;
} west_voice;
void west_init(west_voice *v);
/* 48000 Hz reference only. Caller owns buffers and validates parameters like donor UI. */
void west_render(west_voice *v, int16_t *output, size_t frames, const west_params *p);
#endif

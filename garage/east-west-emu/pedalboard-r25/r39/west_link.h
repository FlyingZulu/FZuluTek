#ifndef R39_WEST_LINK_H
#define R39_WEST_LINK_H
#include "west_voice.h"
/* Garage-only link descriptor. No new runtime port ID, no persisted ABI.
   PCM = prepared immutable excerpt, not an audio-rate insertion.
   MOD = prepared mono audio block, eastSource, when fmCapture absent. */
enum { R39_DRY=0, R39_PCM=1, R39_MOD=2 };
enum { R39_RING=1, R39_MULTI, R39_CRUSH, R39_DECI, R39_FEED, R39_MATIERE, R39_PULSE };
typedef struct {
 unsigned placement,effect;
 const west_sample *pcm;
 const float *mod;
 size_t mod_frames;
} r39_link;
int r39_bind(const west_params *owner,const r39_link *link,size_t frames,west_params *bound);
#endif

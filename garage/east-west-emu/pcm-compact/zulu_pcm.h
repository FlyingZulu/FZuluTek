#ifndef ZULU_PCM_H
#define ZULU_PCM_H
#include <stdint.h>
#define ZPCM_COUNT 58u
#define ZPCM_CYCLE_FRAMES 256u
#define ZPCM_GRAIN_RATE 16000u
#define ZPCM_GRAIN_FRAMES_TOTAL 92800u
typedef struct { char id[32]; uint32_t cycle_offset, grain_offset; uint16_t grain_frames; } zpcm_entry;
extern const zpcm_entry zpcm_catalog[ZPCM_COUNT];
extern const int16_t zpcm_cycles[ZPCM_COUNT*ZPCM_CYCLE_FRAMES];
extern const int8_t zpcm_grains[ZPCM_GRAIN_FRAMES_TOTAL];
extern const int16_t zpcm_decode[256];
int zpcm_find(const char *id);
int16_t zpcm_cycle_at(unsigned id, unsigned phase);
int16_t zpcm_grain_at(unsigned id, unsigned frame);
#endif

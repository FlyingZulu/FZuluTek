#ifndef ZULU_VU_TRACE_H
#define ZULU_VU_TRACE_H
#include "../ui-harmonisation-02/zulu_ui_common.h"
#define ZU_VU_TRACE_COUNT 4
#define ZU_VU_TRACE_HISTORY 240
/* Signed Q15 samples supplied by the existing modulation producers.
 * Producer owns timing; UI calls sample on its chosen independent timebase.
 * State is UI-owned: pass a coherent snapshot, do not call concurrently. */
typedef struct {
    int16_t samples[ZU_VU_TRACE_COUNT][ZU_VU_TRACE_HISTORY];
    uint16_t head, count;
    uint8_t active;
} zu_vu_trace;
typedef struct {
    int x0, x_end, y, radius; /* inclusive finger endpoint; radius 1..2 native px */
} zu_vu_trace_geometry;
void zu_vu_trace_reset(zu_vu_trace *v);
void zu_vu_trace_sample(zu_vu_trace *v, const int16_t q15[4], uint8_t active);
uint16_t zu_vu_trace_color(unsigned channel, bool lit);
/* Draw on freshly composed common header+meter. The caller supplies one byte
 * per pixel of the (2*radius+1)-row strip, surface stride, first row y-radius
 * (1 = protect), including meter and glyphs; no writes
 * outside the ring's strip. lit_end comes from the existing Master VU pixel
 * endpoint, not computed from LFO or Labos. No allocation, no DSP, no scanlines. */
bool zu_vu_trace_draw(zu_surface *s, const uint8_t *protect, size_t protect_len,
                      zu_vu_trace_geometry g, int lit_end, const zu_vu_trace *v);
#endif

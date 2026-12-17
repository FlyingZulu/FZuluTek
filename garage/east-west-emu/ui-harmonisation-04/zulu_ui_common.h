#ifndef ZULU_UI_COMMON_H
#define ZULU_UI_COMMON_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
/* RGB565 surface/strip owned by caller. No allocation, no sound, no routing. */
typedef struct { uint16_t *pixels; int w,h,stride; } zu_surface;
typedef enum { ZU_PEDALBOARD, ZU_TOOLS, ZU_LFO, ZU_LABOS, ZU_FAMILY_COUNT } zu_family;
typedef enum { ZU_LOOP, ZU_GATED } zu_loop_mode;
typedef enum { ZU_BADGE_FX, ZU_BADGE_POW } zu_fx_badge;
/* Selection depends only on widget activation; individual effects never drive it. */
zu_fx_badge zu_fx_badge_for_widget(bool pow_widget_active);
uint16_t zu_rgb565(unsigned r,unsigned g,unsigned b);
bool zu_draw_family(zu_surface *s,int x,int y,zu_family family,bool negative,bool no_input_active);
/* Caller supplies actual state and first-recorded source color. Selected is independent.
   The primitive only paints AUDIO-only content; MIDI, mixed, and empty stay at caller. */
bool zu_draw_audio_slot(zu_surface *s,int x,int y,int w,int h,zu_loop_mode mode,
                       bool active,bool selected,uint16_t source_color);
/* Native font from exact v06 paths. Page and label ID are stable, not time/frame.
   Unsupported chars fail before writing any pixels; use existing numeric atlas for values. */
int zu_hand_variant(char c,uint32_t page,uint32_t label,unsigned occurrence);
int zu_hand_measure(const char *text,int height,bool negative,uint32_t page,uint32_t label);
/* Largest existing native size that fits an existing rectangle, including glyph
   padding. Returns 0 if no size fits/unsupported. Draw at rect.x+1, rect.y+2.
   No automatic change of validated page geometry. */
int zu_hand_fit_height(const char *text,int width,int height,bool negative,uint32_t page,uint32_t label);
bool zu_hand_draw(zu_surface *s,int x,int y,const char *text,int height,
                  bool negative,uint16_t ink,uint32_t page,uint32_t label);
#endif

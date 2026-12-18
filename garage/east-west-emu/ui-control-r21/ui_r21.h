#ifndef UI_R21_H
#define UI_R21_H
#include "ui_r20.h"
/* Pure renderer. art index supplied explicitly by donor; not a parameter/port ID.
   Pedalboard indexes follow R19 catalogue, Tools indexes follow R18 rack plan. */
typedef struct {
 uint32_t instance; /* must match associated slot */
 uint8_t face; /* PB 0..23 or Tools 0..8 */
 uint8_t negative_mask; /* existing selection state, bits K1..K4 */
 uint8_t reference_count; int8_t reference[UI20_POINTS]; /* optional actual comparison trace */
 int8_t focus; /* -1 none, K0..3 if active readout */
 const char *value_text; /* optional already formatted, from donor; never guessed units */
 uint32_t revision; /* must match current frame */
} ui21_visual;
typedef struct { uint32_t revision,detail_instance; ui21_visual slots[4]; } ui21_view;
/* UI owner provides detail_instance only for an existing detail gesture. No new mapping. */
bool ui21_render(zu_surface *,const ui20_state *,const ui20_frame *,const ui21_view *);
/* Single entry point for the four families; R20 unchanged for Labos/LFO. */
bool ui21_render_page(zu_surface *,const ui20_state *,const ui20_frame *,const ui21_view *);
const char *ui21_face_name(ui20_page,unsigned);
uint16_t ui21_face_color(ui20_page,unsigned);
#endif

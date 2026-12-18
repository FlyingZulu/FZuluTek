#ifndef UI_R20_H
#define UI_R20_H
#include "zulu_fx_style.h"
/* UI only. Tokens supplied by adapter, never inferred from names, slots or ports.
   Snapshot and all pointed-to strings are immutable until next UI dispatch/render. */
#define UI20_MAX_SLOTS 4
#define UI20_KNOBS 4
#define UI20_POINTS 32
typedef enum { UI20_PB, UI20_TOOLS, UI20_LFO, UI20_LABOS, UI20_PAGES } ui20_page;
typedef enum { UI20_NATURE, UI20_MACHINE, UI20_OTHER } ui20_kind;
typedef struct { uint32_t parameter; const char *label; unsigned base,effective,mod_id; uint16_t color,mod_color; } ui20_param;
typedef struct {
 uint32_t instance; const char *name; ui20_kind kind; bool active;
 ui20_param p[4]; /* actual K1-K4 mapping supplied by donor, 0 means unbound */
 uint8_t sample_count; int8_t samples[UI20_POINTS]; /* real telemetry, normalized -100..100 */
 bool xy_valid[2]; uint8_t x[2],y[2]; /* actual XY state normalized 0..100 */
 uint8_t art; /* 0..8: Labos original face identity; 255 not supplied */
} ui20_slot;
typedef struct {
 uint32_t revision; ui20_page page; uint8_t rack,count; /* rack: 0..2 for Tools */
 ui20_slot slots[4];
} ui20_frame;
typedef struct { ui20_page page; uint32_t selected[UI20_PAGES]; bool detail,cd; ui20_page previous; } ui20_state;
typedef enum { UI20_REC_LFO, UI20_LFO_KEY, UI20_REC_K, UI20_SELECT_STEP, UI20_K_DELTA, UI20_BACK } ui20_gesture;
typedef struct { ui20_gesture type; uint8_t k; int16_t delta; } ui20_event;
typedef struct {
 uint32_t revision,instance,parameter; ui20_page page; uint8_t rack,k; int16_t delta;
} ui20_command;
typedef bool (*ui20_send)(void *,const ui20_command *);
/* Backend-side gate: use with CURRENT authoritative frame under adapter lock.
   Forwards only exact matching identities/revision/rack/K; no parameter conversion. */
bool ui20_gate_route(const ui20_frame *current,const ui20_command *,ui20_send backend,void *);
typedef enum { UI20_UNHANDLED, UI20_LOCAL, UI20_SENT, UI20_REJECTED, UI20_NEED_FRAME } ui20_result;
void ui20_init(ui20_state *,ui20_page);
bool ui20_frame_ok(const ui20_frame *);
/* Donor navigation supplies selection for Pedalboard/Tools without new gestures. */
bool ui20_select_instance(ui20_state *,const ui20_frame *,uint32_t);
ui20_result ui20_event_apply(ui20_state *,const ui20_frame *,ui20_event,ui20_send,void *);
/* Existing renderer owns y0..45 and all approved Pedalboard/Tools bodies.
   This function never paints them. Labos/LFO candidate body, real-state-only. */
bool ui20_render(zu_surface *,const ui20_state *,const ui20_frame *);
/* Common control renderer for existing approved page rectangles. */
bool ui20_knob(zu_surface *,const ui20_param *,int x,int y,int r,bool selected,zfx_shape);
#endif

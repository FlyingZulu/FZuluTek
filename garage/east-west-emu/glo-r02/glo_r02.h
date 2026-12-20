#ifndef ZULU_GLO_R02_H
#define ZULU_GLO_R02_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
/* Garage only: semantic adapter, not wire ABI or engine IDs. All nonzero
 * IDs, revisions, instance/owner tokens and permission rows come from the
 * actual dispatcher. No heap, mutation of sound or DSP callback. */
typedef enum {
 GLO_PLACE, GLO_CLOCK, GLO_RESTART,
 GLO_TEMPO_OPEN, GLO_SWING, GLO_FLY_OPEN, GLO_SAVE_OPEN,
 GLO_BPM, GLO_SIGNATURE, GLO_TAP, GLO_BACK, GLO_KIND_COUNT
} glo_kind;
typedef enum { GLO_CLOSED, GLO_LIST, GLO_TEMPO } glo_screen;
typedef enum { GLO_POST, GLO_PRE_C, GLO_PRE_M } glo_place;
typedef enum { GLO_FREE, GLO_SYNC } glo_clock;
typedef struct {
 uint32_t owner, instance, parameter; /* stable opaque tokens */
 glo_kind kind;
 int32_t value; /* enums semantic above, numeric native domain supplied */
 uint8_t allowed; /* enum semantic bitmask; zero otherwise */
} glo_target;
typedef struct {
 uint32_t revision, kit, page, instance, epoch, global_scope;
 uint32_t last_accepted; /* owner-side event watermark within epoch */
 glo_screen screen;
 size_t count;
 const glo_target *targets; /* immutable under owner's control lock */
} glo_frame;
typedef enum { GLO_SELECT, GLO_ALGO, GLO_ACTIVATE, GLO_TAP_GLO, GLO_EXISTING_BACK } glo_input;
typedef enum { GLO_OP_STEP, GLO_OP_ENUM, GLO_OP_OPEN, GLO_OP_TAP, GLO_OP_BACK } glo_op;
typedef struct {
 glo_input input;
 glo_kind selected; /* from actual menu focus; no knob-number mapping */
 int16_t delta; /* owner-defined raw relative event */
 bool has_choice; /* enum resolver must supply explicit allowed semantic choice */
 int32_t choice;
 uint32_t request, tick; /* nonzero ordered event-id; owner clock tick only for tap */
} glo_event;
typedef struct {
 uint32_t revision, kit, page, instance, epoch, global_scope, request;
 uint32_t owner,target_instance,parameter;
 glo_screen screen;
 glo_input input;
 glo_kind kind;
 glo_op op;
 int32_t expected, value; /* value only for enum */
 int16_t delta;
 uint32_t tick;
} glo_command;
typedef enum { GLO_UNHANDLED, GLO_LOCAL, GLO_READY, GLO_REJECTED } glo_result;
typedef bool (*glo_accept)(void *,const glo_command *);
/* Plan returns READY only with an initialized command; otherwise no output
 * mutation. LIST SELECT is LOCAL navigation owned by existing dispatcher.
 * No assumed wrap, entry gesture, exit shortcut or automatic defaults. */
bool glo_frame_ok(const glo_frame *);
bool glo_order(const glo_frame *,glo_kind out[GLO_KIND_COUNT],size_t *count);
glo_result glo_plan(const glo_frame *,const glo_event *,glo_command *);
/* Execute only against current authoritative snapshot under owner's lock;
 * accept atomically validates resources, queues and records request watermark,
 * or refuses without mutation. Accepted != applied/ACK; UI waits for snapshot.
 * Revision+epoch must never be reused while a command can be outstanding. */
bool glo_route(const glo_frame *,const glo_command *,glo_accept,void *);
#endif

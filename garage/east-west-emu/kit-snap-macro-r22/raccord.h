#ifndef R22_RACCORD_H
#define R22_RACCORD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Candidate local adapter guard; no wire format, mapping, encoder math,
   data format KIT or allocation. All tokens/permissions supplied by owner.
   Must execute under owner's lock; accept() must enqueue or refuse atomically.
   A successful enqueue is NOT a successful musical recall. */
typedef enum { R22_KIT, R22_SNAP, R22_MACRO } r22_origin;
enum { R22_ALLOW_SNAP=1, R22_ALLOW_MACRO=2, R22_SNAP_CONTROL=4, R22_MANUAL=8 };
typedef struct { uint32_t instance, parameter; unsigned flags; } r22_target;
typedef struct { uint32_t revision, kit; size_t count; const r22_target *targets; } r22_frame;
typedef struct { uint32_t instance,parameter; int32_t value; } r22_write;
typedef struct {
 uint32_t revision,kit;
 r22_origin origin;
 uint32_t recall_token; /* opaque owner-supplied KIT token; no parameter list */
 size_t count;
 const r22_write *writes; /* native owner-defined units; no conversion here */
} r22_request;
typedef bool (*r22_accept)(void *,const r22_request *);
/* Reject entire stale/invalid batch. For live manual targets the resolver
   must recompute batch without those targets; no policy after release. */
bool r22_route(const r22_frame *,const r22_request *,r22_accept,void *);
#endif

#ifndef ZULU_BOOST_WORKER_H
#define ZULU_BOOST_WORKER_H
#include "boost_safe.h"
typedef struct { unsigned next; } zs_worker;
/* One page-level operation per call, NOT a latency bound for FatFs or USB.
 * Single worker, known live handles, voice array corresponds to readers.
 * Returns ZB_EMPTY when no eligible page, ZB_IO on a failed operation. */
int zs_worker_tick(zs_worker *w,zb_storage *z,zs_voice v[ZB_TRACKS]);
/* Called by the main-loop media owner on a verified drive-loss event.
 * No disk operations or lifecycle mutations; recorder final is forbidden. */
void zs_worker_media_lost(zb_storage *z,zs_voice v[ZB_TRACKS]);
/* Pure selector; UINT_MAX means no eligible operation. */
unsigned zs_worker_select(const zs_worker *w,const zb_storage *z);
#endif

#ifndef ZULU_BOOST_H
#define ZULU_BOOST_H
#include <stdatomic.h>
#include <stdint.h>
#include <stddef.h>
#include "fatfs/ff.h"

enum { ZB_RING = 16384, ZB_PAGE = 4096, ZB_TRACKS = 4 };
enum { ZB_OK=0, ZB_EMPTY=1, ZB_FULL=2, ZB_INVALID=-1, ZB_IO=-2 };
/* One producer, one consumer; lifecycle operations only while quiescent.
   Uint32 counters wrap naturally; outstanding distance <= ZB_RING. */
typedef struct {
    _Atomic uint32_t put, get;
    uint8_t bytes[ZB_RING];
} zb_ring;
typedef struct {
    FIL file;
    zb_ring ring;
    uint32_t start, size, pos, rate;
    unsigned channels;
    int opened, io_error;
} zb_reader;
typedef struct {
    FIL file;
    zb_ring ring;
    uint32_t bytes, rate;
    unsigned channels;
    int opened;
    _Atomic int failed;
    char partial[64], final[64];
} zb_recorder;
typedef struct {
    zb_reader reader[ZB_TRACKS];
    zb_recorder recorder;
    uint8_t staging[ZB_PAGE]; /* strictly worker-owned */
} zb_storage;
void zb_init(zb_storage *z);
uint32_t zb_available(const zb_ring *r);
int zb_reader_open(zb_reader *r,const char *path,uint32_t rate,unsigned channels);
int zb_reader_fill(zb_reader *r,uint8_t scratch[ZB_PAGE]);
int zb_reader_render(zb_reader *r,void *out,uint32_t frames);
int zb_reader_close(zb_reader *r);
int zb_record_open(zb_recorder *r,const char *partial,const char *final,uint32_t rate,unsigned channels);
int zb_record_push(zb_recorder *r,const void *pcm,uint32_t frames);
int zb_record_drain(zb_recorder *r,uint8_t scratch[ZB_PAGE]);
int zb_record_finish(zb_recorder *r,uint8_t scratch[ZB_PAGE]);
#endif

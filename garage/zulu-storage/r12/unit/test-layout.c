#include "boost.h"
#include "boost_worker.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
static zb_storage z;
static void check_layout(unsigned tracks,unsigned cap){
 assert(zb_layout(&z,tracks,cap)==ZB_OK);
 for(unsigned i=0;i<ZB_TRACKS;i++){
  zb_ring *r=&z.reader[i].ring;
  assert(r->cap==(i<tracks?ZB_RING:0));
  assert(r->bytes==(i<tracks?z.pcm_pool+i*ZB_RING:NULL));
 }
 assert(z.recorder.ring.bytes==z.pcm_pool+tracks*ZB_RING);
 assert(z.recorder.ring.cap==cap && z.recorder.ring.bytes+cap<=z.pcm_pool+sizeof z.pcm_pool);
}
static unsigned char value(unsigned f){return (unsigned char)((f*71+17)%251);}
int main(void){
 zb_init(&z);
 const unsigned caps[]={16384,24576,26624,28672,32768,49152,53248,57344,65536};
 for(unsigned tracks=1;tracks<=4;tracks++)for(unsigned ci=0;ci<9;ci++){unsigned cap=caps[ci];
  if(tracks*ZB_RING+cap>ZB_POOL_BYTES){
   uint8_t *old=z.recorder.ring.bytes; assert(zb_layout(&z,tracks,cap)==ZB_INVALID);assert(z.recorder.ring.bytes==old);continue;
  }
  check_layout(tracks,cap);
  z.reader[0].opened=1;
  assert(zb_layout(&z,1,ZB_RING)==ZB_INVALID);
  z.reader[0].opened=0;
  z.recorder.opened=1;z.recorder.channels=2;z.recorder.rate=44100;
  assert(zb_layout(&z,1,ZB_RING)==ZB_INVALID);
  za_store(&z.recorder.failed,0);
  uint32_t origin=UINT32_MAX-511;
  za_store(&z.recorder.ring.put,origin);za_store(&z.recorder.ring.get,origin);
  z.recorder.ring.put_off=z.recorder.ring.get_off=cap-512;
  unsigned char pcm[1024];
  for(unsigned k=0;k<cap/1024;k++){
   for(unsigned i=0;i<1024;i++)pcm[i]=value(k*1024+i);
   assert(zb_record_push(&z.recorder,pcm,256)==ZB_OK);
  }
  assert(zb_available(&z.recorder.ring)==cap);
  assert(zb_record_push(&z.recorder,pcm,256)==ZB_FULL);
  assert(za_load(&z.recorder.failed)==1);
  for(unsigned i=0;i<cap;i++)assert(z.recorder.ring.bytes[(cap-512+i)%cap]==value(i));
  for(unsigned t=0;t<tracks;t++){
   zb_reader *r=&z.reader[t];r->channels=1;r->rate=44100;r->opened=1;
   za_store(&r->ring.get,origin);za_store(&r->ring.put,origin+512);
   r->ring.get_off=ZB_RING-256;r->ring.put_off=256;
   for(unsigned i=0;i<512;i++)r->ring.bytes[(ZB_RING-256+i)%ZB_RING]=value(i+t);
   unsigned char out[512];assert(zb_reader_render(r,out,256)==ZB_OK);
   for(unsigned i=0;i<512;i++)assert(out[i]==value(i+t));
   assert(zb_available(&r->ring)==0);assert(r->ring.get_off==256);r->opened=0;
  }
  z.recorder.opened=0;
 }
 check_layout(2,65536);z.reader[0].opened=1;z.reader[0].channels=1;z.reader[0].rate=44100;
 z.recorder.opened=1;z.recorder.rate=48000;z.recorder.channels=2;za_store(&z.recorder.failed,0);
 za_store(&z.reader[0].ring.get,0);za_store(&z.reader[0].ring.put,4096);
 za_store(&z.recorder.ring.get,0);za_store(&z.recorder.ring.put,4096);
 zs_worker w={0};assert(zs_worker_select(&w,&z)==0); // capture slack 61440 bytes, product would overflow old cross product
 za_store(&z.recorder.ring.put,65536-1024);assert(zs_worker_select(&w,&z)==ZB_TRACKS);
 /* An impossible producer distance must seal capture, never overwrite. */
 z.reader[0].opened=0;z.recorder.opened=0;check_layout(1,32768);z.recorder.opened=1;z.recorder.channels=2;z.recorder.rate=44100;
 za_store(&z.recorder.failed,0);za_store(&z.recorder.ring.get,0);za_store(&z.recorder.ring.put,32769);
 unsigned char before[1024], pcm[1024];memset(pcm,73,sizeof pcm);memcpy(before,z.recorder.ring.bytes,1024);
 assert(zb_record_push(&z.recorder,pcm,256)==ZB_FULL);assert(za_load(&z.recorder.failed)==1);assert(!memcmp(before,z.recorder.ring.bytes,1024));
 puts("PASS corrupt distance sealed, no overwrite");
 puts("PASS layouts 16/24/26/28/32/48/52/56/64KiB, refusal while open, no alias, uint32 wrap, full sticky, reader PCM, exact rate comparison");
 return 0;
}

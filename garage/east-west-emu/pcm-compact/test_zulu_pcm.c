#include "zulu_pcm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
 unsigned total=0;
 for(unsigned i=0;i<ZPCM_COUNT;i++){
  const zpcm_entry *e=&zpcm_catalog[i];
  assert(zpcm_find(e->id)==(int)i);
  assert(e->cycle_offset==i*256u);
  assert(e->grain_offset==total && e->grain_frames>0);
  assert(e->grain_offset+e->grain_frames<=ZPCM_GRAIN_FRAMES_TOTAL);
  int min=32767,max=-32768,gmin=32767,gmax=-32768;
  for(unsigned j=0;j<256;j++){int a=zpcm_cycle_at(i,j);if(a<min)min=a;if(a>max)max=a;assert(a==zpcm_cycle_at(i,j+256));}
  for(unsigned j=0;j<e->grain_frames;j++){int a=zpcm_grain_at(i,j);if(a<gmin)gmin=a;if(a>gmax)gmax=a;}
  assert(max>min && gmax>gmin);
  assert(zpcm_grain_at(i,e->grain_frames)==0);
  total+=e->grain_frames;
 }
 assert(total==ZPCM_GRAIN_FRAMES_TOTAL);
 assert(zpcm_find("not-a-real-id")==-1);
 assert(zpcm_find(NULL)==-1);
 assert(zpcm_cycle_at(ZPCM_COUNT,0)==0);
 assert(zpcm_grain_at(ZPCM_COUNT,0)==0);
 for(unsigned i=0;i<20;i++){char k[5];snprintf(k,sizeof k,"w%u",i);assert(zpcm_find(k)>=0);}
 printf("PASS %u entries: names, offsets, non-silence, cycle wrap, bounds, 20 legacy IDs; data %zu bytes\n",ZPCM_COUNT,sizeof(zpcm_cycles)+sizeof(zpcm_grains)+sizeof(zpcm_decode));
 return 0;
}

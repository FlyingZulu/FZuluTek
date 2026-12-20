/* Garage only: R28 shared-reader ABI, distinct from R09 historical FM.
 * Pre-resolve four plans off callback, LPG path only, independent bus. */
#include "../profile.h"
#include "atek_voice.h"
#include "bank_route.h"
#include <math.h>
#include <stdint.h>
static at_voice_t east;
static west_voice west;
static float e[256];
static int16_t w[280];
static unsigned rem,seq,west_frames;
static west_params plans[4];
static uint32_t he=2166136261u,hw=2166136261u,he8,hw8,frames8;
static r28_request off(void){return(r28_request){NULL,R28_INTERNAL,false};}
static r28_request req(const char*id,enum r28_path path,bool rev){return(r28_request){id,path,rev};}
static int make(unsigned k, int mode,r28_request c,r28_request m){
 r28_plan plan; west_params p={.note=60,.mode=mode,.gateMode=WEST_LPG,.grainMs=60,.releaseControl=70,.amount=.25f,.decaySeconds=.5f,.harmonics=.3f,.fmRatio=2,.fmDepth=.4f,.fmMix=.1f,.attackMs=4,.grainPosition=.2f,.grainSpread=.2f,.grainMix=1,.grainWindow=.7f,.lpg=1};
 if(!r28_prepare(&plan,c,m)||!r28_bind(&p,&plan))return 0;
 plans[k]=p;return 1;
}
int r08_owners_start(void){
 if(!R08_OWNERS)return 1;
 at_init(&east,44100.f);east.requested_model=2;east.east_envelope=1;east.east_attack_ms=4;east.east_sustain=.55f;east.east_decay_ms=200;east.east_release_ms=100;
 at_set(&east,AT_CUTOFF,.70f);at_set(&east,AT_RESONANCE,.20f);at_gate(&east,1,60,0,0);
 west_init(&west);rem=seq=west_frames=0;he=hw=2166136261u;he8=hw8=frames8=0;
 const char *a=zpcm_catalog[0].id,*b=zpcm_catalog[1].id;
 return make(0,WEST_FM,off(),off())&&make(1,WEST_GRANULAR,req(a,R28_DIRECT,false),off())&&make(2,WEST_GRANULAR,req(b,R28_GRAIN,true),off())&&make(3,WEST_FM,req(a,R28_CYCLE,false),req(b,R28_GRAIN,false));
}
int r08_owners_run(unsigned n){
 if(!R08_OWNERS)return 1;if(n>256)return 0;
 if(seq%240==0)at_gate(&east,1,60,0,0);
 if(seq%240==160)at_gate(&east,0,60,0,0);
 at_render(&east,e,n);
 rem+=n*48000u;unsigned k=rem/44100u;rem%=44100u;if(k>280)return 0;
 west_params p=plans[(seq/180)%4];if(seq%240>=160)p.note=-1;
 west_render(&west,w,k,&p);west_frames+=k;
 for(unsigned i=0;i<n;i++)if(!isfinite(e[i]))return 0;
 if(seq<8192){const unsigned char *b=(const unsigned char*)e;for(unsigned i=0;i<n*4;i++)he=(he^b[i])*16777619u;
 b=(const unsigned char*)w;for(unsigned i=0;i<k*2;i++)hw=(hw^b[i])*16777619u;}
 seq++;if(seq==8192){he8=he;hw8=hw;frames8=west_frames;}
 return 1;
}
unsigned r08_owners_bytes(void){return sizeof east+sizeof west+sizeof e+sizeof w+sizeof plans;}
unsigned r10_east_hash(void){return he8&0x7fffffffu;}
unsigned r10_west_hash(void){return hw8&0x7fffffffu;}
unsigned r10_west_frames(void){return frames8;}

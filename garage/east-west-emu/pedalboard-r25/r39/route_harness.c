/* Use existing WEST voice + R26 N2 copy, actual port pointer owners.
   Identical fixture to R37; two independent mono instances invoked by caller. */
#include "west_link.h"
#include "n2_core.h"
#include <assert.h>
#include <math.h>
#include <string.h>
void west_render_r26(west_voice*,int16_t*,size_t,const west_params*,N2Blend*,int);
int route_audition(const int16_t *pcm,const int16_t *staged_pcm,int frames,const float *mod,const float *staged_mod,int16_t *out,unsigned n,unsigned block,unsigned placement,unsigned effect){
 if(!pcm||!mod||!out||frames<1||n>168000||!block)return 0;
 west_sample source={pcm,frames,48000},stage={staged_pcm,frames,48000};west_voice v;N2Blend gate;
 west_init(&v);n2_init(&gate,1);
 west_params p={.mode=WEST_FM,.gateMode=WEST_LPG,.note=60,.grainMs=60,.releaseControl=100,
 .decaySeconds=1.6f,.fmRatio=2,.fmDepth=.75f,.fmMix=.06f,.attackMs=9,.grainPosition=.15f,
 .grainSpread=.2f,.grainMix=1,.grainWindow=.8f,.lpg=1,.directCarrier=true,.captured=&source};
 for(unsigned i=0;i<n;){
  unsigned end=i<144000?144000:n;if(end>n)end=n;unsigned k=end-i<block?end-i:block;
  p.note=i<144000?60:-1;p.eastSource=mod+i;
  r39_link link={.placement=placement,.effect=effect,.pcm=placement==R39_PCM?&stage:0,
    .mod=placement==R39_MOD&&staged_mod?staged_mod+i:0,.mod_frames=placement==R39_MOD?k:0};
  west_params next;
  if(!r39_bind(&p,&link,k,&next))return 0;
  west_render_r26(&v,out+i,k,&next,&gate,1);i+=k;
 }
 return 1;
}
int route_negative_tests(void){
 int16_t src[4]={1,2,3,4},dst[4]={2,3,4,5};
 float raw[4]={0,.2f,0,-.2f},ok[4]={0,.1f,0,-.1f},bad[4]={0,NAN,0,0},loud[4]={0,1.1f,0,0};
 west_sample orig={src,4,48000},prepared={dst,4,48000},same={src,4,48000},wrongrate={dst,4,44100},shortpcm={dst,3,48000};
 west_params p={.mode=WEST_FM,.directCarrier=true,.captured=&orig,.eastSource=raw},q,sentinel;
 memset(&sentinel,0x51,sizeof sentinel);unsigned total=0;
 #define REJECT(L) do { q=sentinel; assert(!r39_bind(&p,&(L),4,&q)&&memcmp(&q,&sentinel,sizeof q)==0);total++; } while(0)
 r39_link l={.placement=R39_PCM,.effect=R39_RING,.pcm=&prepared};assert(r39_bind(&p,&l,4,&q)&&q.captured==&prepared&&q.eastSource==raw);
 l.effect=99;REJECT(l);l.effect=R39_MULTI;l.pcm=&same;REJECT(l);l.pcm=&wrongrate;REJECT(l);l.pcm=&shortpcm;REJECT(l);l.pcm=0;REJECT(l);l.pcm=&prepared;
 p.directCarrier=false;REJECT(l);p.directCarrier=true;p.captured=0;REJECT(l);p.captured=&orig;p.mode=WEST_FOLD;REJECT(l);p.mode=WEST_FM;
 l=(r39_link){.placement=R39_MOD,.effect=R39_PULSE,.mod=ok,.mod_frames=4};assert(r39_bind(&p,&l,4,&q)&&q.captured==&orig&&q.eastSource==ok);
 p.fmCapture=&orig;REJECT(l);p.fmCapture=0;p.eastSource=0;REJECT(l);p.eastSource=raw;l.mod=raw;REJECT(l);l.mod=bad;REJECT(l);l.mod=loud;REJECT(l);l.mod=ok;l.mod_frames=3;REJECT(l);l.mod_frames=4;l.pcm=&prepared;REJECT(l);l.pcm=0;l.placement=99;REJECT(l);
 l=(r39_link){.placement=R39_DRY,.effect=R39_RING};REJECT(l);l.effect=0;assert(r39_bind(&p,&l,4,&q)&&q.captured==p.captured&&q.eastSource==p.eastSource);
 q=sentinel;assert(!r39_bind(&p,&l,4,&p));total++;
 return total;
}

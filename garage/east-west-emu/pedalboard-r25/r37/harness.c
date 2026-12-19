/* Isolated fixture: two separate mono WEST voices run externally for L/R.
   No changes to donor, no runtime stereo/PCM port implied. */
#include "west_voice.h"
#include "n2_core.h"
#include "modfx.h"
#include <assert.h>
#include <math.h>
void west_render_r26(west_voice*,int16_t*,size_t,const west_params*,N2Blend*,int);
void audition(const int16_t *pcm, int frames, const float *mod, int16_t *out, unsigned n, unsigned block){
 west_sample source={pcm,frames,48000};west_voice v;N2Blend gate;
 west_init(&v);n2_init(&gate,1);
 west_params p={.mode=WEST_FM,.gateMode=WEST_LPG,.note=60,.grainMs=60,.releaseControl=100,
 .decaySeconds=1.6f,.fmRatio=2,.fmDepth=.75f,.fmMix=.06f,.attackMs=9,.grainPosition=.15f,
 .grainSpread=.2f,.grainMix=1,.grainWindow=.8f,.lpg=1,.directCarrier=true,.captured=&source};
 for(unsigned i=0;i<n;){
  unsigned end=i<144000?144000:n;if(end>n)end=n;unsigned k=end-i<block?end-i:block;
  p.note=i<144000?60:-1;p.eastSource=mod+i;
  west_render_r26(&v,out+i,k,&p,&gate,1);i+=k;
 }
}
void modfx(unsigned id,const float*l,const float*r,float*a,float*b,unsigned n,unsigned block){
 r36_phaser p;r36_ring q;
 if(id<2)assert(r36_phaser_init(&p,48000,id?6:4,.42f,.8f,.3f,.5f));
 else{float hz[3]={24,180,880};assert(id<5&&r36_ring_init(&q,48000,hz[id-2],0,.25f,.6f));}
 for(unsigned i=0;i<n;){unsigned k=n-i<block?n-i:block;
 if(id<2)r36_phaser_process(&p,l+i,r+i,a+i,b+i,k);
 else r36_ring_process(&q,l+i,r+i,a+i,b+i,k);i+=k;}
}

/* Authentic R30 C voice, not executable product. Full double precision
 * donor must remain intact; SDK soft-double gate is intentionally retained.
 * This only verifies whether full actual voice can build on SDK. */
#include "west_voice.h"
#include "n2_core.h"
#include "scoped.h"
#include "plat.h"
static west_voice v;
static N2Blend n;
static int16_t pcm[279];
static volatile uint32_t r15_owner_hash=2166136261u,r15_owner_frames,r15_owner_error;
void west_render_r26(west_voice*,int16_t*,size_t,const west_params*,N2Blend*,int);
void r15_owner_init(void){west_init(&v);n2_init(&n,1);}
void r15_owner_render(void){
 west_params p={.note=60,.mode=WEST_GRANULAR,.gateMode=WEST_LPG,.grainMs=60,.releaseControl=70,.amount=.13f,.decaySeconds=.7f,.harmonics=0,.fmRatio=2.37f,.fmDepth=.75f,.fmMix=.13f,.attackMs=4,.grainPosition=.2f,.grainSpread=.2f,.grainMix=1,.grainWindow=.7f,.lpg=1};
 r30_request c={{"w8",R28_GRAIN,false},R30_D2_SOFT};
 r30_request m={{0,R28_INTERNAL,false},R30_REFERENCE};
 r28_plan plan;
 if(!r30_prepare(&plan,c,m)||!r28_bind(&p,&plan)){r15_owner_error++;return;}
 west_render_r26(&v,pcm,279,&p,&n,1);
 uint32_t h=r15_owner_hash;for(unsigned i=0;i<279;i++)h=(h^(uint16_t)pcm[i])*16777619u;r15_owner_hash=h;r15_owner_frames+=279;
}

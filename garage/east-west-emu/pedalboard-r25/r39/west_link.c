#include "west_link.h"
#include <math.h>
/* No ownership transfer. Caller retains original and staged audio for the
   full voice lifetime; producer must never alias the input with its output.
   Failure leaves bound untouched. Format fixed to donor's 48k reference. */
int r39_bind(const west_params *owner,const r39_link *link,size_t frames,west_params *bound){
 if(!owner||!link||!bound||owner==bound)return 0;
 west_params next=*owner;
 if(link->placement==R39_DRY){
  if(link->effect||link->pcm||link->mod||link->mod_frames)return 0;
 }else{
  if(link->effect<R39_RING||link->effect>R39_PULSE||owner->mode!=WEST_FM)return 0;
  if(link->placement==R39_PCM){
   if(link->mod||link->mod_frames||!owner->directCarrier||!owner->captured||!link->pcm)return 0;
   const west_sample *o=owner->captured,*p=link->pcm;
   if(!o->pcm||!p->pcm||o->pcm==p->pcm||o->rate!=48000||p->rate!=o->rate||o->frames<1||p->frames!=o->frames)return 0;
   next.captured=p;
  }else if(link->placement==R39_MOD){
   if(link->pcm||owner->fmCapture||!owner->eastSource||!link->mod||owner->eastSource==link->mod||link->mod_frames<frames)return 0;
   /* Diagnostic nominal bound, not a new physical/FM1 port contract.
      Reject instead of applying an unapproved clamp or normalization. */
   for(size_t i=0;i<frames;i++)if(!isfinite(link->mod[i])||fabsf(link->mod[i])>1)return 0;
   next.eastSource=link->mod;
  }else return 0;
 }
 *bound=next;return 1;
}

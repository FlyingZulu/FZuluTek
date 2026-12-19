/* Garage R38 — candidate for saw-up Tremolo (shape index 3), fixed settings.
   Reference arithmetic, double host diagnostic; not yet FM1 firmware.
   Other shapes and all existing states/ports are intentionally outside this prototype. */
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#define TAU (2.0*3.1415926535897932384626433832795)
typedef struct {
 double phase, inc, depth, mix, from;
 unsigned length, pos, smooth;
} trem_saw;
int trem_saw_init(trem_saw *s,unsigned sr,double rate,double depth,double mix,unsigned smooth){
 if(!s || (sr!=44100 && sr!=48000) || !isfinite(rate)||rate<0||rate>1 ||
    !isfinite(depth)||depth<0||depth>1 || !isfinite(mix)||mix<0||mix>1 || smooth>1) return 0;
 unsigned length=(sr*8+500)/1000;
 *s=(trem_saw){0,.05*pow(2,7*rate)*TAU/sr,depth,mix,0,length,length,smooth};
 return 1;
}
void trem_saw_render(trem_saw *s,const float *l,const float *r,float *ol,float *orr,size_t count){
 for(size_t i=0;i<count;i++){
  double raw=2*(s->phase/TAU)-1,w=raw;
  if(s->smooth && s->pos<s->length){
   double t=(double)s->pos/(s->length-1),h=t*t*(3-2*t);
   w=s->pos==s->length-1?raw:s->from+h*(raw-s->from);
   s->pos++;
  }
  double amp=1-s->depth*(.5+.5*w),a=l[i],b=r[i];
  ol[i]=(float)(a+s->mix*(a*amp-a));
  orr[i]=(float)(b+s->mix*(b*amp-b));
  s->phase+=s->inc;
  if(s->phase>=TAU){s->phase-=TAU;if(s->smooth){s->from=raw;s->pos=0;}}
 }
}

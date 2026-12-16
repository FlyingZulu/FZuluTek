/* SPDX-License-Identifier: GPL-3.0-or-later
 * Mechanical comparison port of WestVoice.java, WestGranular.java, EnvelopeLego.java
 * from WestBlOk 0021 bdcdda80. Donor credits retained: FM topology from FlyingZulu
 * FZuluTek bass_engines.c. Float/double expression boundaries follow Java. */
#include "west_voice.h"
#include <math.h>
#include <string.h>
#define RATE 48000
#define TAU (2.0 * 3.14159265358979323846)
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static int mini(int a,int b){return a<b?a:b;}
static int maxi(int a,int b){return a>b?a:b;}
static int jround(float x){return (int)floor((double)x+0.5);}
static float release_ms(int p){float x=mini(p,200)/200.f; return 5.f+(6000.f-5.f)*x*x*x;}
static float drone_level(int p){return maxi(0,p-200)/100.f;}
static void trigger(west_envelope *e){e->attack=0;e->decay=1;}
static float env_next(west_envelope *e,bool gate,float a,float d,float r,float s,float drone){
    if(gate){e->attack=minf(1.f,e->attack+a);e->level=e->attack*e->attack*(3.f-2.f*e->attack)*(s+(1.f-s)*e->decay);if(e->attack>=1.f)e->decay*=d;}
    else{if(e->wasGated)e->releaseStart=e->level;float target=e->releaseStart*drone;e->level=target+(e->level-target)*r;if(fabsf(e->level-target)<1e-6f)e->level=target;}
    e->wasGated=gate;return e->level;
}
static void begin(west_grain *g,const west_sample *s,float pos){g->capture=s;g->edgeScale=s?500.f/s->rate:0;g->windowStart=0;g->windowEnd=s?s->frames:0;g->playhead=s?pos*(s->frames-1):0;for(int i=0;i<4;i++)g->age[i]=-1;g->next=g->untilGrain=0;}
static void window(west_grain *g,float p,float frac){if(!g->capture)return;int n=g->capture->frames;int len=mini(n,maxi(2,frac<=0?g->capture->rate/2:jround(frac*n)));int s=jround(maxf(0,minf(1,p))*(n-len)),e=s+len;if(g->windowStart==s&&g->windowEnd==e)return;g->windowStart=s;g->windowEnd=e;g->playhead=maxf(s,minf(e-1,g->playhead));for(int i=0;i<4;i++)if(g->heads[i]<s||g->heads[i]>=e)g->age[i]=-1;}
static float wrap(west_grain *g,float x){if(x>=g->windowStart&&x<g->windowEnd)return x;float len=g->windowEnd-g->windowStart,off=fmodf(x-g->windowStart,len),w=g->windowStart+(off<0?off+len:off);return w<g->windowEnd?w:g->windowStart;}
static float read_sample(west_grain *g,float x,int start,int end){int l=(int)x,r=l+1==end?start:l+1;const int16_t *s=g->capture->pcm;float val=s[l]+(x-l)*(s[r]-s[l]);float edge=minf(x-start,end-x),fade=minf(1.f,edge*g->edgeScale);return val*(fade*fade*(3.f-2.f*fade))/32768.f;}
static float direct_frame(west_grain *g,float x,bool rev){int n=g->capture->frames;return read_sample(g,rev?n-1-x:x,0,n);}
static float direct(west_grain *g,float pitch){if(!g->capture||g->playhead<0||g->playhead>=g->capture->frames)return 0;int n=g->capture->frames,rate=g->capture->rate;float step=pitch*rate/RATE;if(n<16){float value=read_sample(g,g->playhead,0,n);g->playhead+=step;return value;}bool rev=step<0;float travel=rev?n-1-g->playhead:g->playhead;int end=n-mini(n/8,rate/125),start=maxi(0,end-rate/9),overlap=maxi(1,mini((end-start)/4,rate/100));float ws=start+overlap;if(travel>=end)travel=ws+fmodf(travel-end,end-ws);float value=direct_frame(g,travel,rev);if(travel>=end-overlap){float blend=(travel-(end-overlap))/overlap;value+=blend*(direct_frame(g,start+blend*overlap,rev)-value);}float next=travel+fabsf(step);if(next>=end)next=ws+fmodf(next-end,end-ws);g->playhead=rev?n-1-next:next;return value;}
static float grain(west_grain *g,float pitch,float pos,int length,float spread,float wet){if(!g->capture)return 0;pitch*=g->capture->rate/(float)RATE;g->mix+=.003f*(wet-g->mix);float dry=read_sample(g,g->playhead,g->windowStart,g->windowEnd);g->playhead=wrap(g,g->playhead+pitch);if(g->untilGrain<=0){g->random=g->random*UINT32_C(1664525)+UINT32_C(1013904223);float off=(g->random>>8)/16777216.f-.5f;g->heads[g->next]=wrap(g,(pos+off*spread)*(g->capture->frames-1));g->age[g->next]=0;g->next=(g->next+1)%4;g->untilGrain=length/4;}g->untilGrain--;float cloud=0;for(int i=0;i<4;i++){if(g->age[i]<0)continue;if(g->age[i]>=length){g->age[i]=-1;continue;}float shape=1.f-fabsf(2.f*g->age[i]/length-1.f);cloud+=shape*read_sample(g,g->heads[i],g->windowStart,g->windowEnd);g->heads[i]=wrap(g,g->heads[i]+pitch);g->age[i]++;}return dry+g->mix*(.5f*cloud-dry);}
static float play(west_grain *g,bool d,bool rev,float pitch,float pos,int len,float spread,float mix){if(rev)pitch=-pitch;return d?direct(g,pitch):grain(g,pitch,pos,len,spread,mix);}
static const float ratios[6]={1.f,2.02f,2.93f,4.18f,5.43f,6.8f},levels[6]={.38f,.23f,.15f,.11f,.08f,.05f};
static void strike(west_voice *v){v->modalAttack=0;for(int m=0;m<6;m++){double freq=v->increment*ratios[m],angle=TAU*freq,decay=.52/(1.+m*.62);v->modeDecay[m]=exp(-1./(RATE*decay));v->modeFeedback[m]=2*cos(angle);v->modeAmplitude[m]=levels[m];v->modeDrive[m]=freq<.45?sin(angle):0;v->modeCurrent[m]=v->modeDrive[m];v->modePrevious[m]=0;}}
static float modal(west_voice *v,float sustain,float brightness,float input,bool driven){double sample=0;for(int m=0;m<6;m++){double floor=sustain*levels[m];v->modeAmplitude[m]=floor+(v->modeAmplitude[m]-floor)*v->modeDecay[m];double color=.88+brightness*m*.53;sample+=color*v->modeAmplitude[m]*v->modeCurrent[m];double next=v->modeFeedback[m]*v->modeCurrent[m]-v->modePrevious[m];if(driven){double pole=.995;next=pole*(v->modeFeedback[m]*v->modeCurrent[m]-pole*v->modePrevious[m])+.01*input*v->modeDrive[m];}v->modePrevious[m]=v->modeCurrent[m];v->modeCurrent[m]=fabs(next)<1e-20f?0:next;}return(float)(sample*1.04);}
void west_init(west_voice *v){memset(v,0,sizeof *v);v->lastNote=-1;v->lpgAmount=v->sourceLevel=v->modalAttack=v->compressionGain=v->envelope.decay=1;v->granular.random=v->modulatorGrains.random=12345;}
void west_render(west_voice *v,int16_t *out,size_t count,const west_params *p){
    int mode=p->mode,note=p->note;bool changed=mode!=v->lastMode,newnote=note>=0&&note!=v->lastNote,pc=p->captured!=0,pm=mode==WEST_FM&&p->fmCapture!=0,em=mode==WEST_FM&&p->eastSource!=0;
    const west_sample *mc=mode==WEST_FM?p->fmCapture:0;
    bool sc=v->granular.capture!=p->captured||p->directCarrier!=v->lastPcmCarrier||p->reverseCarrier!=v->lastReverseCarrier;
    bool modc=v->modulatorGrains.capture!=mc||p->directModulator!=v->lastPcmModulator||p->reverseModulator!=v->lastReverseModulator;
    if(newnote||sc)begin(&v->granular,p->captured,p->directCarrier?(p->reverseCarrier?1.f:0.f):p->grainPosition);
    if(newnote||modc)begin(&v->modulatorGrains,mc,p->directModulator?(p->reverseModulator?1.f:0.f):p->grainPosition);
    v->lastReverseCarrier=p->reverseCarrier;v->lastReverseModulator=p->reverseModulator;v->lastPcmCarrier=p->directCarrier;v->lastPcmModulator=p->directModulator;
    if(sc||modc||v->lastEastModulator!=em){v->transitionFrom=v->lastSignal;v->transitionFade=1;}v->lastEastModulator=em;
    float gp=note<0?(float)(v->increment*RATE/261.6256):(float)pow(2,(note-60)/12.0);int gl=p->grainMs*RATE/1000;
    if(pc&&!p->directCarrier)window(&v->granular,p->grainPosition,p->grainWindow);
    if(pm&&!p->directModulator)window(&v->modulatorGrains,p->grainPosition,p->grainWindow);
    if((mode==WEST_MODAL||v->lastMode==WEST_MODAL)&&(changed||(note>=0&&note!=v->lastNote))){v->transitionFrom=v->lastSignal;v->transitionFade=1;}
    if(changed)v->sourceLevel=0;
    if(newnote){v->increment=440*pow(2,(note-69)/12.0)/RATE;trigger(&v->envelope);if(mode==WEST_MODAL)strike(v);}
    if(changed&&mode==WEST_MODAL&&note>=0&&!newnote)strike(v);
    v->lastNote=note;v->lastMode=mode;
    float decay=(float)exp(-6.9/(RATE*p->decaySeconds)),release=(float)exp(-6.9/(RATE*release_ms(p->releaseControl)/1000.f)),attack=1000.f/(RATE*maxf(1.f,p->attackMs)),drone=drone_level(p->releaseControl);
    for(size_t i=0;i<count;i++){
        v->strikeMix+=.003f*((p->percussive?1.f:0.f)-v->strikeMix);v->level=env_next(&v->envelope,note>=0,attack,decay,release,.70f-.52f*v->strikeMix,drone);
        v->fold+=.003f*(p->amount-v->fold);v->fmAmount+=.003f*(p->fmDepth-v->fmAmount);v->fmBalance+=maxf(-.003f,minf(.003f,p->fmMix-v->fmBalance));v->overtone+=.003f*(p->harmonics-v->overtone);v->sourceLevel+=.008f*(1.f-v->sourceLevel);
        float ex;switch(mode){
        case WEST_GRANULAR: ex=play(&v->granular,p->directCarrier,p->reverseCarrier,gp,p->grainPosition,gl,p->grainSpread,p->grainMix);break;
        case WEST_MODAL:{float in=pc?play(&v->granular,p->directCarrier,p->reverseCarrier,gp,p->grainPosition,gl,p->grainSpread,p->grainMix):0;ex=modal(v,.36f*maxf(1.f-v->strikeMix,drone),v->overtone,in,pc);break;}
        case WEST_FM:{v->modulatorPhase+=p->fmRatio*v->increment;v->modulatorPhase-=floor(v->modulatorPhase);double index=3*v->fmAmount*(.3f+.7f*v->fmAmount);float mod=(float)sin(TAU*v->modulatorPhase);if(pm)mod=play(&v->modulatorGrains,p->directModulator,p->reverseModulator,gp*p->fmRatio,p->grainPosition,gl,p->grainSpread,p->grainMix);else if(em)mod=p->eastSource[i];float car;if(pc){float scale=1.f+1.5f*v->fmAmount*mod;car=play(&v->granular,p->directCarrier,p->reverseCarrier,p->directCarrier?maxf(.01f,gp*scale):gp*scale,p->grainPosition,gl,p->grainSpread,p->grainMix);}else{float m=pm||em?maxf(-1.f,minf(1.f,3.f*mod)):mod;car=(float)sin(TAU*(v->phase+index*m));}if(v->overtone>0){float second=(float)sin(2*TAU*v->phase);car+=.55f*v->overtone*(second-car);}ex=(1.f-v->fmBalance)*car+v->fmBalance*mod;break;}
        default:ex=pc?play(&v->granular,p->directCarrier,p->reverseCarrier,gp,p->grainPosition,gl,p->grainSpread,p->grainMix):(float)sin(TAU*v->phase);break;}
        if(mode==WEST_FOLD&&v->overtone>0){float second=(float)sin(2*TAU*v->phase);ex+=.55f*v->overtone*(second-ex);}
        float sample=ex*v->sourceLevel;
        if(mode==WEST_MODAL){sample*=v->modalAttack;v->modalAttack=minf(1.f,v->modalAttack+1.f/(.002f*RATE));if(v->fold>.0001f){float driven=sample*(1.f+2.3f*v->fold);float wrapped=driven+1.f-4.f*(float)floor((driven+1.f)/4.f);float edge=fabsf(wrapped-2.f),knee=.12f;if(edge<knee)edge=.5f*(edge*edge/knee+knee);else if(edge>2.f-knee){float distance=2.f-edge;edge=2.f-.5f*(distance*distance/knee+knee);}sample+=v->fold*((1.f-edge)-sample);}}
        else{sample*=1+4*v->fold;float reflected=sample+1;reflected-=4*(float)floor(reflected/4);sample=1-fabsf(reflected-2);}
        float opening=mode==WEST_MODAL?.82f:.60f;v->low+=(.012f+opening*v->level*v->level)*(sample-v->low);float closed=1.f-v->level;v->highPassLow+=(.008f+.60f*closed*closed)*(sample-v->highPassLow);v->highPassMix+=.003f*((p->gateMode==WEST_HPG?1.f:0.f)-v->highPassMix);v->bandPassMix+=.003f*((p->gateMode==WEST_BPG?1.f:0.f)-v->bandPassMix);if(v->bandPassMix>1e-6f){v->bandLow+=(.045f+.20f*v->level*v->level)*(sample-v->bandLow);v->bandBase+=(.045f+.35f*closed*closed)*(v->bandLow-v->bandBase);}else v->bandLow=v->bandBase=0;
        v->lpgAmount+=.003f*(p->lpg-v->lpgAmount);float filtered=v->low+v->highPassMix*(sample-v->highPassLow-v->low)+v->bandPassMix*(v->bandLow-v->bandBase-v->low);float gate=v->lpgAmount==1.f?filtered:sample+v->lpgAmount*(filtered-sample);float signal=gate*v->level;
        v->compressorMix+=.003f*((p->compression>0?1.f:0.f)-v->compressorMix);if(v->compressorMix>1e-6f){float mag=fabsf(signal),speed=mag>v->compressorEnvelope?(p->compression==2?.012f:.0042f):.00025f;v->compressorEnvelope+=speed*(mag-v->compressorEnvelope);float threshold=p->compression==2?.20f:.30f,gain=p->compression==2?2.f:1.41f;if(v->compressorEnvelope>threshold){float slope=p->compression==2?.5f:2.f/3.f;float reduced=threshold+(v->compressorEnvelope-threshold)*slope;gain*=reduced/v->compressorEnvelope;}v->compressionGain+=.025f*(gain-v->compressionGain);signal+=v->compressorMix*(v->compressionGain-1.f)*signal;}else{v->compressorEnvelope=0;v->compressionGain=1;}
        if(v->transitionFade>0){signal+=v->transitionFade*(v->transitionFrom-signal);v->transitionFade=maxf(0.f,v->transitionFade-1.f/(.004f*RATE));}v->lastSignal=signal;float pcm=(10500.f/32767.f)*signal,amplitude=fabsf(pcm);if(amplitude>.85f){float excess=amplitude-.85f;pcm=copysignf(.85f+.13f*excess/(.13f+excess),pcm);}out[i]=(int16_t)(32767.f*pcm);v->phase+=v->increment;if(v->phase>=1)v->phase-=1;
    }
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Shared source reader, derived from WestGranular C comparison port 0021.
 * Keep the original capture algorithm and separate the new periodic bank path. */
#include "pcm_source.h"
#include <math.h>
#define RATE 48000
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static int mini(int a,int b){return a<b?a:b;}
static int maxi(int a,int b){return a>b?a:b;}
static int jround(float x){return (int)floor((double)x+0.5);}
#define DESC(i) {0,ZPCM_CYCLE_FRAMES,48000,ZULU_CYCLE,i}
static const west_sample cycles[ZPCM_COUNT]={
DESC(0),DESC(1),DESC(2),DESC(3),DESC(4),DESC(5),DESC(6),DESC(7),DESC(8),DESC(9),DESC(10),DESC(11),DESC(12),DESC(13),DESC(14),DESC(15),DESC(16),DESC(17),DESC(18),DESC(19),DESC(20),DESC(21),DESC(22),DESC(23),DESC(24),DESC(25),DESC(26),DESC(27),DESC(28),DESC(29),DESC(30),DESC(31),DESC(32),DESC(33),DESC(34),DESC(35),DESC(36),DESC(37),DESC(38),DESC(39),DESC(40),DESC(41),DESC(42),DESC(43),DESC(44),DESC(45),DESC(46),DESC(47),DESC(48),DESC(49),DESC(50),DESC(51),DESC(52),DESC(53),DESC(54),DESC(55),DESC(56),DESC(57)
};
#undef DESC
#define DESC(i) {0,1600,ZPCM_GRAIN_RATE,ZULU_GRAIN,i}
static const west_sample grains[ZPCM_COUNT]={
DESC(0),DESC(1),DESC(2),DESC(3),DESC(4),DESC(5),DESC(6),DESC(7),DESC(8),DESC(9),DESC(10),DESC(11),DESC(12),DESC(13),DESC(14),DESC(15),DESC(16),DESC(17),DESC(18),DESC(19),DESC(20),DESC(21),DESC(22),DESC(23),DESC(24),DESC(25),DESC(26),DESC(27),DESC(28),DESC(29),DESC(30),DESC(31),DESC(32),DESC(33),DESC(34),DESC(35),DESC(36),DESC(37),DESC(38),DESC(39),DESC(40),DESC(41),DESC(42),DESC(43),DESC(44),DESC(45),DESC(46),DESC(47),DESC(48),DESC(49),DESC(50),DESC(51),DESC(52),DESC(53),DESC(54),DESC(55),DESC(56),DESC(57)
};
#undef DESC
const west_sample *zulu_sample_select(const char *id, unsigned kind){
    int i=id?zpcm_find(id):-1;
    if(i<0)return 0;
    if(kind==ZULU_CYCLE)return &cycles[i];
    if(kind==ZULU_GRAIN && zpcm_catalog[i].grain_frames==grains[i].frames)return &grains[i];
    return 0;
}
int16_t zulu_sample_frame(const west_sample *s,unsigned frame){
    if(!s || frame>=(unsigned)s->frames)return 0;
    if(s->bank_kind==ZULU_CYCLE)return zpcm_cycle_at(s->bank_id,frame);
    if(s->bank_kind==ZULU_GRAIN)return zpcm_grain_at(s->bank_id,frame);
    return s->pcm?s->pcm[frame]:0;
}
void zulu_sample_begin(west_grain *g,const west_sample *s,float pos){g->capture=s;g->edgeScale=s?500.f/s->rate:0;g->windowStart=0;g->windowEnd=s?s->frames:0;g->playhead=s?pos*(s->frames-1):0;for(int i=0;i<4;i++)g->age[i]=-1;g->next=g->untilGrain=0;}
void zulu_sample_window(west_grain *g,float p,float frac){if(!g->capture)return;int n=g->capture->frames;int len=mini(n,maxi(2,frac<=0?g->capture->rate/2:jround(frac*n)));int s=jround(maxf(0,minf(1,p))*(n-len)),e=s+len;if(g->windowStart==s&&g->windowEnd==e)return;g->windowStart=s;g->windowEnd=e;g->playhead=maxf(s,minf(e-1,g->playhead));for(int i=0;i<4;i++)if(g->heads[i]<s||g->heads[i]>=e)g->age[i]=-1;}
static float wrap(west_grain *g,float x){if(x>=g->windowStart&&x<g->windowEnd)return x;float len=g->windowEnd-g->windowStart,off=fmodf(x-g->windowStart,len),w=g->windowStart+(off<0?off+len:off);return w<g->windowEnd?w:g->windowStart;}
static float read_sample(west_grain *g,float x,int start,int end){int l=(int)x,r=l+1==end?start:l+1;float left=zulu_sample_frame(g->capture,l),right=zulu_sample_frame(g->capture,r);float val=left+(x-l)*(right-left);float edge=minf(x-start,end-x),fade=minf(1.f,edge*g->edgeScale);return val*(fade*fade*(3.f-2.f*fade))/32768.f;}
static float direct_frame(west_grain *g,float x,bool rev){int n=g->capture->frames;return read_sample(g,rev?n-1-x:x,0,n);}
static float direct(west_grain *g,float pitch){if(!g->capture||g->playhead<0||g->playhead>=g->capture->frames)return 0;
    /* Bank cycles are periodic waveforms, not captured audio. Loop without
       capture-edge attenuation, at the same MIDI C4 base as the donor. */
    if(g->capture->bank_kind==ZULU_CYCLE){
        float x=g->playhead;unsigned l=(unsigned)x;
        float a=zulu_sample_frame(g->capture,l),b=zulu_sample_frame(g->capture,(l+1)%ZPCM_CYCLE_FRAMES);
        float out=(a+(x-l)*(b-a))/32768.f;
        g->playhead=wrap(g,x+pitch*(261.625565f*ZPCM_CYCLE_FRAMES/RATE));
        return out;
    }int n=g->capture->frames,rate=g->capture->rate;float step=pitch*rate/RATE;if(n<16){float value=read_sample(g,g->playhead,0,n);g->playhead+=step;return value;}bool rev=step<0;float travel=rev?n-1-g->playhead:g->playhead;int end=n-mini(n/8,rate/125),start=maxi(0,end-rate/9),overlap=maxi(1,mini((end-start)/4,rate/100));float ws=start+overlap;if(travel>=end)travel=ws+fmodf(travel-end,end-ws);float value=direct_frame(g,travel,rev);if(travel>=end-overlap){float blend=(travel-(end-overlap))/overlap;value+=blend*(direct_frame(g,start+blend*overlap,rev)-value);}float next=travel+fabsf(step);if(next>=end)next=ws+fmodf(next-end,end-ws);g->playhead=rev?n-1-next:next;return value;}
static float grain(west_grain *g,float pitch,float pos,int length,float spread,float wet){if(!g->capture)return 0;pitch*=g->capture->rate/(float)RATE;g->mix+=.003f*(wet-g->mix);float dry=read_sample(g,g->playhead,g->windowStart,g->windowEnd);g->playhead=wrap(g,g->playhead+pitch);if(g->untilGrain<=0){g->random=g->random*UINT32_C(1664525)+UINT32_C(1013904223);float off=(g->random>>8)/16777216.f-.5f;g->heads[g->next]=wrap(g,(pos+off*spread)*(g->capture->frames-1));g->age[g->next]=0;g->next=(g->next+1)%4;g->untilGrain=length/4;}g->untilGrain--;float cloud=0;for(int i=0;i<4;i++){if(g->age[i]<0)continue;if(g->age[i]>=length){g->age[i]=-1;continue;}float shape=1.f-fabsf(2.f*g->age[i]/length-1.f);cloud+=shape*read_sample(g,g->heads[i],g->windowStart,g->windowEnd);g->heads[i]=wrap(g,g->heads[i]+pitch);g->age[i]++;}return dry+g->mix*(.5f*cloud-dry);}
float zulu_sample_play(west_grain *g,bool d,bool rev,float pitch,float pos,int len,float spread,float mix){if(rev)pitch=-pitch;return d?direct(g,pitch):grain(g,pitch,pos,len,spread,mix);}

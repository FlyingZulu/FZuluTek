/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "east_pcm.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#define BLOCK 128
#define N 96
typedef struct { double energy; float peak; uint64_t hash; } measure;
static void sample(measure *m,float y){
    assert(isfinite(y));m->energy+=(double)y*y;float a=fabsf(y);if(a>m->peak)m->peak=a;
    int32_t q=(int32_t)roundf(y*1000000);m->hash=(m->hash^(uint32_t)q)*UINT64_C(1099511628211);
}
static void east_setup(at_voice_t *v){
    v->requested_model=2;v->east_envelope=1;v->east_attack_ms=4;v->east_sustain=.55f;v->east_decay_ms=200;v->east_release_ms=100;
    at_set(v,AT_CUTOFF,.85f);at_set(v,AT_RESONANCE,.12f);at_set(v,AT_WAVE,0);
}
static measure east_route(const char *id,unsigned kind,unsigned slot){
    east_pcm_voice e;east_pcm_init(&e);east_setup(&e.voice);
    e.voice.osc_mix=slot?1.f:0.f;
    assert(east_pcm_select(&e,slot,id,kind));
    assert(!east_pcm_select(&e,slot,"absent",kind));
    assert(e.osc[slot].selected==zulu_sample_select(id,kind));
    at_gate(&e.voice,1,60,0,0);float out[BLOCK];measure m={0};
    for(int b=0;b<N;b++){
        if(b==80)at_gate(&e.voice,0,60,0,0);
        east_pcm_render(&e,out,b<80?60:-1,0,0,.2f,2880,.2f,1,.75f);
        if(b>=8&&b<80)for(unsigned j=0;j<BLOCK;j++)sample(&m,out[j]);
    }
    assert(m.energy>1e-8 && m.peak<4.f);return m;
}
static west_params west_config(void){
    return (west_params){.note=60,.mode=WEST_FOLD,.gateMode=WEST_LPG,.grainMs=60,.releaseControl=70,.amount=.15f,.decaySeconds=.5f,.harmonics=0,.fmRatio=1,.fmDepth=.4f,.fmMix=0,.attackMs=4,.grainPosition=.2f,.grainSpread=.2f,.grainMix=1,.grainWindow=.75f,.lpg=1};
}
static measure west_route(const char *id,unsigned kind,unsigned slot){
    west_voice v;west_init(&v);west_params p=west_config();const west_sample *s=zulu_sample_select(id,kind);assert(s);
    if(slot){p.mode=WEST_FM;p.fmCapture=s;p.directModulator=kind==ZULU_CYCLE;p.fmMix=1;}
    else{p.mode=kind==ZULU_GRAIN?WEST_GRANULAR:WEST_FOLD;p.captured=s;p.directCarrier=kind==ZULU_CYCLE;}
    int16_t out[BLOCK];measure m={0};
    for(int b=0;b<N;b++){
        if(b==80)p.note=-1;
        west_render(&v,out,BLOCK,&p);
        if(b>=8&&b<80)for(unsigned j=0;j<BLOCK;j++)sample(&m,out[j]/32768.f);
    }
    assert(m.energy>1e-8 && m.peak<=1.f);return m;
}
static void bypass(void){
    east_pcm_voice e;east_pcm_init(&e);east_setup(&e.voice);at_voice_t ref=e.voice;
    at_gate(&e.voice,1,60,0,0);at_gate(&ref,1,60,0,0);
    float a[BLOCK],b[BLOCK];
    for(int i=0;i<96;i++){
        east_pcm_render(&e,a,60,0,0,.2f,2880,.2f,1,.75f);
        at_render(&ref,b,BLOCK);assert(!memcmp(a,b,sizeof a));
    }
}
static void independence(void){
    const west_sample *a=zulu_sample_select(zpcm_catalog[0].id,ZULU_GRAIN),*b=zulu_sample_select(zpcm_catalog[1].id,ZULU_GRAIN);
    west_grain x={.random=12345},y={.random=12345},ref={.random=12345};
    zulu_sample_begin(&x,a,.2f);zulu_sample_begin(&y,b,.4f);zulu_sample_begin(&ref,a,.2f);
    for(int i=0;i<20000;i++){
        if(i==10000)zulu_sample_begin(&y,a,.7f);
        float u=zulu_sample_play(&x,false,false,1,.2f,2880,.2f,1);
        (void)zulu_sample_play(&y,false,false,1,.4f,2880,.2f,1);
        float r=zulu_sample_play(&ref,false,false,1,.2f,2880,.2f,1);
        assert(u==r);
    }
}
int main(void){
    assert(!zulu_sample_select(0,ZULU_GRAIN));assert(!zulu_sample_select("absent",ZULU_CYCLE));assert(!zulu_sample_select(zpcm_catalog[0].id,999));
    bypass();independence();
    uint64_t hash[8][ZPCM_COUNT];double low[8];for(int c=0;c<8;c++)low[c]=1e10;
    puts("id,east_osc1_cycle,east_osc2_cycle,east_osc1_grain,east_osc2_grain,west_carrier_cycle,west_fm_cycle,west_carrier_grain,west_fm_grain");
    for(unsigned i=0;i<ZPCM_COUNT;i++){
        const char *id=zpcm_catalog[i].id;const west_sample *s=zulu_sample_select(id,ZULU_GRAIN),*t=zulu_sample_select(id,ZULU_CYCLE);
        assert(s&&t&&s!=t&&s->bank_id==i&&t->bank_id==i);
        for(unsigned j=0;j<ZPCM_CYCLE_FRAMES;j++)assert(zulu_sample_frame(t,j)==zpcm_cycle_at(i,j));
        for(unsigned j=0;j<zpcm_catalog[i].grain_frames;j++)assert(zulu_sample_frame(s,j)==zpcm_grain_at(i,j));
        measure m[8]={east_route(id,ZULU_CYCLE,0),east_route(id,ZULU_CYCLE,1),east_route(id,ZULU_GRAIN,0),east_route(id,ZULU_GRAIN,1),west_route(id,ZULU_CYCLE,0),west_route(id,ZULU_CYCLE,1),west_route(id,ZULU_GRAIN,0),west_route(id,ZULU_GRAIN,1)};
        printf("%s",id);
        for(int c=0;c<8;c++){double rms=sqrt(m[c].energy/(72*BLOCK));if(rms<low[c])low[c]=rms;hash[c][i]=m[c].hash;printf(",%.8f",rms);for(unsigned n=0;n<i;n++)assert(hash[c][n]!=hash[c][i]);}
        puts("");
    }
    fprintf(stderr,"PASS %u x 8 = %u audio renders, distinct per route; EAST bypass exact, independent readers; host state East %zu West %zu bytes\n",ZPCM_COUNT,ZPCM_COUNT*8,sizeof(east_pcm_voice),sizeof(west_voice));
    for(int c=0;c<8;c++)fprintf(stderr,"route %d min RMS %.8f\n",c,low[c]);
}

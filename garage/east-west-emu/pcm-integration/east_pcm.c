/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Reference EAST 0186 archived with WEST 0021. No modification of atek_voice.c. */
#include "east_pcm.h"
#include <math.h>
#include <string.h>
void east_pcm_init(east_pcm_voice *v){
    memset(v,0,sizeof *v);at_init(&v->voice,48000);
    for(unsigned i=0;i<2;i++){v->osc[i].player.random=12345;v->osc[i].key=-1;}
}
bool east_pcm_select(east_pcm_voice *v,unsigned slot,const char *id,unsigned kind){
    if(slot>=2)return false;
    const west_sample *s=kind==ZULU_CAPTURE&&!id?0:zulu_sample_select(id,kind);
    if(!s && (id||kind!=ZULU_CAPTURE))return false;
    v->osc[slot].selected=s;return true;
}
void east_pcm_render(east_pcm_voice *v,float out[EAST_PCM_BLOCK],int note,float cents,float fm,
                     float pos,int len,float spread,float mix,float win){
    float inputs[2][EAST_PCM_BLOCK];const float *ports[2]={0,0};
    for(unsigned i=0;i<2;i++){
        east_pcm_slot *s=&v->osc[i];bool newkey=note>=0&&s->key!=note;
        if(!s->selected){if(s->player.capture)zulu_sample_begin(&s->player,0,0);if(note>=0)s->key=note;continue;}
        bool direct=s->selected->bank_kind==ZULU_CYCLE;
        if(s->player.capture!=s->selected||newkey)
            zulu_sample_begin(&s->player,s->selected,direct?(s->reverse?1:0):pos);
        if(note>=0)s->key=note;
        if(!direct)zulu_sample_window(&s->player,pos,win);
        float pitch=(float)pow(2,((s->key<0?60:s->key)-60+(i?cents:0)/100.0)/12.0);
        for(unsigned j=0;j<EAST_PCM_BLOCK;j++)inputs[i][j]=zulu_sample_play(&s->player,direct,s->reverse,pitch,pos,len,spread,mix);
        ports[i]=inputs[i];
    }
    at_render_sources(&v->voice,out,EAST_PCM_BLOCK,0,ports[0],ports[1],fm);
}

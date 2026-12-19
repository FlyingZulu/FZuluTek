#include "raccord.h"
#include "ui_r20.h"
#include "zulu_macro_rnd.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* Entirely fixture data: numbers are NOT parameter IDs in FM-1. */
typedef struct {uint32_t rev,kit; int32_t first,second; unsigned calls; bool refuse;} backend;
static bool accept(void *p,const r22_request *r){
 backend *b=p;b->calls++;
 if(b->refuse)return false;
 if(r->origin==R22_KIT){
  if(r->recall_token!=9001)return false;
  b->kit=42;b->rev++;b->first=12;b->second=34;return true;
 }
 int32_t a=b->first,c=b->second;
 for(size_t i=0;i<r->count;i++){
  if(r->writes[i].value<0||r->writes[i].value>65535)return false;
  if(r->writes[i].parameter==111)a=r->writes[i].value;
  else if(r->writes[i].parameter==222)c=r->writes[i].value;
  else return false;
 }
 b->first=a;b->second=c;return true;
}
static bool manual(void *p,const ui20_command *c){backend *b=p;b->first+=c->delta;return true;}
static void run(void){
 r22_target targets[]={{101,111,3},{102,222,3},{103,333,7}};
 r22_frame f={1,41,3,targets};backend b={1,41,10,20,0,false};
 r22_write w[]={{101,111,25},{102,222,30}};
 r22_request r={1,41,R22_SNAP,0,2,w};
 assert(r22_route(&f,&r,accept,&b)&&b.first==25&&b.second==30);
 /* Kit owner changes revision; reject stale SNAP and MACRO. */
 r22_request k={1,41,R22_KIT,9001,0,NULL};
 assert(r22_route(&f,&k,accept,&b)&&b.kit==42&&b.rev==2);
 f.revision=b.rev;f.kit=b.kit;unsigned n=b.calls;
 assert(!r22_route(&f,&r,accept,&b)&&b.calls==n);
 r.origin=R22_MACRO;assert(!r22_route(&f,&r,accept,&b)&&b.calls==n);
 r.revision=2;r.kit=42;
 /* Existing R20 manual route used unchanged, donor marks active gesture. */
 ui20_frame uf={0};uf.revision=2;uf.page=UI20_LFO;uf.count=1;
 uf.slots[0].instance=101;uf.slots[0].name="fixture";uf.slots[0].p[0].parameter=111;uf.slots[0].p[0].label="test";
 ui20_command cmd={2,101,111,UI20_LFO,0,0,5};
 assert(ui20_gate_route(&uf,&cmd,manual,&b)&&b.first==17);
 targets[0].flags|=R22_MANUAL;
 assert(!r22_route(&f,&r,accept,&b)&&b.first==17&&b.second==34&&b.calls==n);
 r.writes=w+1;r.count=1;
 assert(r22_route(&f,&r,accept,&b)&&b.first==17&&b.second==30);
 /* No recursive SNAP-control write, missing target, duplicate or wrong kit. */
 r22_write bad={103,333,4};r.writes=&bad;n=b.calls;
 for(unsigned i=R22_SNAP;i<=R22_MACRO;i++){r.origin=(r22_origin)i;assert(!r22_route(&f,&r,accept,&b));}
 bad.instance=999;assert(!r22_route(&f,&r,accept,&b));bad.instance=0;assert(!r22_route(&f,&r,accept,&b));
 targets[0].flags&=~R22_MANUAL;r22_write dup[]={w[0],w[0]};
 r.writes=dup;r.count=2;assert(!r22_route(&f,&r,accept,&b));
 r.writes=w;r.kit=41;assert(!r22_route(&f,&r,accept,&b));
 assert(b.calls==n);
 r.kit=42;w[1].value=99999;assert(!r22_route(&f,&r,accept,&b)&&b.first==17&&b.second==30);
 w[1].value=50;b.refuse=true;assert(!r22_route(&f,&r,accept,&b)&&b.first==17&&b.second==30);
 b.refuse=false;
 /* Real candidate RND: generate preview without touching source or owner;
    caller selects resolved parameter/position, not newly invented mapping. */
 uint16_t src[384]={0},preview[384];n=b.calls;
 assert(zr_generate(src,preview,6,64,1,16,16,ZR_MIX,0,123));
 assert(b.calls==n&&b.first==17&&b.second==30);
 for(size_t i=0;i<384;i++)assert(src[i]==0);
 w[0].value=preview[16];r.count=1;
 assert(r22_route(&f,&r,accept,&b)&&b.first==preview[16]&&b.second==30);
}
int main(void){run();run();puts("PASS twice: fixture KIT recall/revision, SNAP selective route, MACRO preview/commit, manual R20, stale/unknown/duplicate/control/atomic rejection");}

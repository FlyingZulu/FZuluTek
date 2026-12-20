#include "glo_r02.h"
static bool context(glo_kind k){return k==GLO_PLACE||k==GLO_CLOCK||k==GLO_RESTART;}
static bool numeric(glo_kind k){return k==GLO_BPM||k==GLO_SIGNATURE||k==GLO_SWING;}
static bool opens(glo_kind k){return k==GLO_TEMPO_OPEN||k==GLO_FLY_OPEN||k==GLO_SAVE_OPEN;}
static uint8_t domain(glo_kind k){return k==GLO_PLACE?7u:(k==GLO_CLOCK||k==GLO_RESTART)?3u:0u;}
static bool visible(glo_screen screen,glo_kind k){
 if(k==GLO_BACK)return screen!=GLO_CLOSED;
 if(screen==GLO_LIST)return context(k)||k==GLO_SWING||opens(k);
 if(screen==GLO_TEMPO)return k==GLO_BPM||k==GLO_SIGNATURE||k==GLO_SWING||k==GLO_TAP;
 return false;
}
static bool allowed(const glo_target *t,int32_t v){
 return v>=0&&v<8&&(t->allowed&(1u<<(unsigned)v))!=0;
}
static const glo_target *find(const glo_frame *f,glo_kind k){
 for(size_t i=0;i<f->count;i++)if(f->targets[i].kind==k)return &f->targets[i];
 return NULL;
}
bool glo_frame_ok(const glo_frame *f){
 if(!f||(unsigned)f->screen>GLO_TEMPO)return false;
 if(f->screen==GLO_CLOSED)return f->count==0;
 if(!f->revision||!f->kit||!f->page||!f->epoch||!f->global_scope||
    f->count>GLO_KIND_COUNT||(!f->targets&&f->count))return false;
 unsigned seen=0;
 for(size_t i=0;i<f->count;i++){
  const glo_target *t=&f->targets[i];glo_kind k=t->kind;
  if((unsigned)k>=GLO_KIND_COUNT||!visible(f->screen,k)||!t->owner||!t->instance||!t->parameter||
     (context(k)&&t->instance!=f->instance)||(seen&(1u<<(unsigned)k)))return false;
  seen|=1u<<(unsigned)k;
  uint8_t d=domain(k);
  if(d){ /* only expose actual choice; placement must contain incumbent POST */
   if((t->allowed&~d)||!allowed(t,t->value)||((t->allowed&(t->allowed-1u))==0)||
      (k==GLO_PLACE&&!(t->allowed&1u)))return false;
  }else if(t->allowed||(!numeric(k)&&t->value))return false;
  for(size_t j=0;j<i;j++){
   const glo_target *a=&f->targets[j];
   if(t->instance==a->instance&&t->parameter==a->parameter)return false;
  }
 }
 return true;
}
bool glo_order(const glo_frame *f,glo_kind out[GLO_KIND_COUNT],size_t *count){
 if(!glo_frame_ok(f)||!out||!count)return false;
 size_t n=0;
 if(f->screen==GLO_TEMPO){
  const glo_kind order[]={GLO_BPM,GLO_SIGNATURE,GLO_SWING,GLO_TAP};
  for(size_t i=0;i<sizeof(order)/sizeof(*order);i++)if(find(f,order[i]))out[n++]=order[i];
 }else for(unsigned k=0;k<GLO_BACK;k++)if(find(f,(glo_kind)k))out[n++]=(glo_kind)k;
 *count=n;return true;
}
static bool input_op(glo_screen screen,glo_input input,glo_kind k,glo_op op){
 if(input==GLO_EXISTING_BACK)return k==GLO_BACK&&op==GLO_OP_BACK;
 if(screen==GLO_TEMPO){
  if(input==GLO_SELECT)return k==GLO_BPM&&op==GLO_OP_STEP;
  if(input==GLO_ALGO)return k==GLO_SIGNATURE&&op==GLO_OP_STEP;
  return input==GLO_TAP_GLO&&k==GLO_TAP&&op==GLO_OP_TAP;
 }
 if(screen!=GLO_LIST)return false;
 if(input==GLO_ACTIVATE)return opens(k)&&op==GLO_OP_OPEN;
 return input==GLO_ALGO&&((domain(k)&&op==GLO_OP_ENUM)||(k==GLO_SWING&&op==GLO_OP_STEP));
}
static bool payload(const glo_target *t,const glo_command *c){
 if(c->expected!=t->value)return false;
 switch(c->op){
 case GLO_OP_ENUM:return domain(t->kind)&&allowed(t,c->value)&&c->value!=t->value&&!c->delta&&!c->tick;
 case GLO_OP_STEP:return numeric(t->kind)&&c->delta!=0&&!c->value&&!c->tick;
 case GLO_OP_TAP:return t->kind==GLO_TAP&&!c->delta&&!c->value;
 case GLO_OP_OPEN:case GLO_OP_BACK:return !c->delta&&!c->value&&!c->tick;
 default:return false;
 }
}
glo_result glo_plan(const glo_frame *f,const glo_event *e,glo_command *out){
 if(!f||!e||!out||!glo_frame_ok(f))return GLO_REJECTED;
 if(f->screen==GLO_CLOSED)return GLO_UNHANDLED;
 if((unsigned)e->input>GLO_EXISTING_BACK)return GLO_UNHANDLED;
 if(e->input==GLO_SELECT&&f->screen==GLO_LIST)return e->delta&&!e->has_choice&&!e->tick?GLO_LOCAL:GLO_REJECTED;
 glo_kind k=e->selected;glo_op op=GLO_OP_STEP;
 if(e->input==GLO_EXISTING_BACK){k=GLO_BACK;op=GLO_OP_BACK;}
 else if(e->input==GLO_TAP_GLO){k=GLO_TAP;op=GLO_OP_TAP;}
 else if(e->input==GLO_ACTIVATE){op=GLO_OP_OPEN;}
 else if(f->screen==GLO_TEMPO){k=e->input==GLO_SELECT?GLO_BPM:GLO_SIGNATURE;}
 else if(domain(k))op=GLO_OP_ENUM;
 if(!e->request||e->request<=f->last_accepted||(unsigned)k>=GLO_KIND_COUNT||
    !input_op(f->screen,e->input,k,op))return GLO_REJECTED;
 const glo_target *t=find(f,k);if(!t)return GLO_REJECTED;
 if((op==GLO_OP_ENUM&&(!e->has_choice||!e->delta))||
    (op!=GLO_OP_ENUM&&e->has_choice)||
    (op!=GLO_OP_TAP&&e->tick)||
    (op!=GLO_OP_STEP&&op!=GLO_OP_ENUM&&e->delta))return GLO_REJECTED;
 glo_command c={.revision=0};
 c.revision=f->revision;c.kit=f->kit;c.page=f->page;c.instance=f->instance;
 c.epoch=f->epoch;c.global_scope=f->global_scope;c.request=e->request;
 c.owner=t->owner;c.target_instance=t->instance;c.parameter=t->parameter;
 c.screen=f->screen;c.input=e->input;c.kind=k;c.op=op;c.expected=t->value;
 if(op==GLO_OP_STEP)c.delta=e->delta;
 if(op==GLO_OP_ENUM)c.value=e->choice;
 if(op==GLO_OP_TAP)c.tick=e->tick;
 if(!payload(t,&c))return GLO_REJECTED;
 *out=c;return GLO_READY;
}
bool glo_route(const glo_frame *f,const glo_command *c,glo_accept accept,void *ctx){
 if(!c||!accept||!glo_frame_ok(f)||f->screen==GLO_CLOSED||
    c->revision!=f->revision||c->kit!=f->kit||c->page!=f->page||c->instance!=f->instance||
    c->epoch!=f->epoch||c->global_scope!=f->global_scope||c->screen!=f->screen||
    !c->request||c->request<=f->last_accepted||(unsigned)c->kind>=GLO_KIND_COUNT||
    !input_op(f->screen,c->input,c->kind,c->op))return false;
 const glo_target *t=find(f,c->kind);
 return t&&c->owner==t->owner&&c->target_instance==t->instance&&c->parameter==t->parameter&&
    payload(t,c)&&accept(ctx,c);
}

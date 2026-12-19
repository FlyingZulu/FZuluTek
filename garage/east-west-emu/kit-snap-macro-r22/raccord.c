#include "raccord.h"
static bool same(uint32_t a,uint32_t b,uint32_t c,uint32_t d){return a==c&&b==d;}
bool r22_route(const r22_frame *f,const r22_request *r,r22_accept accept,void *ctx){
 if(!f||!r||!accept||!f->revision||!f->kit||r->revision!=f->revision||
    r->kit!=f->kit||(unsigned)r->origin>R22_MACRO||(f->count&&!f->targets))return false;
 if(r->origin==R22_KIT){
  /* Owner must authenticate recall token and apply entire KIT atomically. */
  return r->recall_token&&!r->count&&!r->writes&&accept(ctx,r);
 }
 if(r->recall_token||!r->count||!r->writes||r->count>f->count)return false;
 unsigned allow=r->origin==R22_SNAP?R22_ALLOW_SNAP:R22_ALLOW_MACRO;
 for(size_t i=0;i<r->count;i++){
  const r22_write *w=&r->writes[i];if(!w->instance||!w->parameter)return false;
  for(size_t j=0;j<i;j++)if(same(w->instance,w->parameter,r->writes[j].instance,r->writes[j].parameter))return false;
  size_t hits=0;
  for(size_t j=0;j<f->count;j++){
   const r22_target *t=&f->targets[j];
   if(same(w->instance,w->parameter,t->instance,t->parameter)){
    if(!(t->flags&allow)||(t->flags&(R22_SNAP_CONTROL|R22_MANUAL)))return false;
    hits++;
   }
  }
  if(hits!=1)return false;
 }
 return accept(ctx,r);
}

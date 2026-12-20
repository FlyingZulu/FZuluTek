#include "bb_rec_pool.h"
#include "pressure.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bb_rec_pool p;
static uint32_t pos,received,maxq,session=1;
static float l[256],r[256];
static float *source;
static void drain(void){
 bb_rec_view v;
 while(bb_rec_peek(&p,&v)){
  assert(v.session==session);
  for(unsigned j=0;j<v.n;j++){
   assert(!memcmp(&source[(received+j)*2],&v.l[j],4));
   assert(!memcmp(&source[(received+j)*2+1],&v.r[j],4));
  }
  received+=v.n;assert(bb_rec_ack(&p,v.session,v.seq));assert(!bb_rec_ack(&p,v.session,v.seq));
 }
}
static void fill(unsigned n){
 for(unsigned i=0;i<n;i++){l[i]=source[(pos+i)*2];r[i]=source[(pos+i)*2+1];}
}
int main(int argc,char **argv){
 assert(argc==5);unsigned rate=atoi(argv[2]), blackout_ms=atoi(argv[3]), expect_full=atoi(argv[4]);
 FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);long bytes=ftell(f);assert(bytes>0&&bytes%8==0);rewind(f);
 source=malloc(bytes);assert(source);assert(fread(source,1,bytes,f)==(size_t)bytes);fclose(f);
 unsigned frames=bytes/8,overflow=0,firstwarn=UINT32_MAX,firstcrit=UINT32_MAX,minmargin=UINT32_MAX,last_warn_edge=UINT32_MAX,last_crit_edge=UINT32_MAX,prev=ZP_OK;
 assert(bb_rec_init(&p));assert(bb_rec_begin(&p,session));
 while(pos<frames){
  unsigned n=frames-pos<256?frames-pos:256;fill(n);
  unsigned h=atomic_load_explicit(&p.head,memory_order_relaxed),t=atomic_load_explicit(&p.tail,memory_order_acquire);
  zp_margin m=zp_chunks(h-t,p.offset,n);assert(m.valid);
  unsigned level=zp_level(m,rate/10,rate/20); // 100/50 ms bench thresholds
  if(m.frames<minmargin)minmargin=m.frames;
  if(level>=ZP_WARN&&firstwarn==UINT32_MAX)firstwarn=pos;
  if(level>=ZP_CRIT&&firstcrit==UINT32_MAX)firstcrit=pos;
  if(level>=ZP_WARN&&prev<ZP_WARN)last_warn_edge=pos;
  if(level>=ZP_CRIT&&prev<ZP_CRIT)last_crit_edge=pos;
  prev=level;
  bb_rec_result s=bb_rec_write(&p,l,r,n);pos+=s.accepted;
  unsigned pending=atomic_load(&p.head)-atomic_load(&p.tail);if(pending>maxq)maxq=pending;
  if(s.status!=BB_REC_OK){assert(s.status==BB_REC_FULL);overflow++;break;}
  unsigned cycle=pos%(rate*3);
  if(cycle>=rate*blackout_ms/1000)drain();
 }
 bb_rec_stop(&p);
 // If anything is outstanding, begin is refused until the real writer ACKs.
 if(atomic_load(&p.head)!=atomic_load(&p.tail))assert(!bb_rec_begin(&p,2));
 drain();assert(received==pos);assert(!bb_rec_begin(&p,1));
 if(expect_full){assert(overflow&&received<frames&&last_warn_edge<pos&&last_crit_edge<pos);printf("final_warning_lead_frames=%u final_critical_lead_frames=%u\n",pos-last_warn_edge,pos-last_crit_edge);}
 else assert(!overflow&&received==frames);
 printf("rate=%u blackout=%u frames=%u received=%u slots=%u overflow=%u min_margin=%u first_warn=%d first_crit=%d exact=yes\n",rate,blackout_ms,frames,received,maxq,overflow,minmargin,firstwarn==UINT32_MAX?-1:(int)firstwarn,firstcrit==UINT32_MAX?-1:(int)firstcrit);
 // Fresh session and partial flush; stale ACK cannot release new data.
 session=2;assert(bb_rec_begin(&p,session));pos=received=0;
 while(pos<rate){unsigned n=rate-pos<256?rate-pos:256;fill(n);bb_rec_result s=bb_rec_write(&p,l,r,n);assert(s.status==BB_REC_OK&&s.accepted==n);pos+=n;drain();}
 bb_rec_stop(&p);bb_rec_view v;assert(bb_rec_peek(&p,&v)&&!bb_rec_ack(&p,1,v.seq));drain();assert(received==rate);
 printf("rearm=%u fresh_frames=%u old_ack_refused=yes partial_exact=yes\n",session,received);
 free(source);
}

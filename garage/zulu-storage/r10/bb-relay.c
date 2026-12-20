#include "bb_rec_pool.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bb_rec_pool p;
static uint32_t pos,received,maxq;
static float l[256],r[256];
static float *source;
static void drain(void){
 bb_rec_view v;
 while(bb_rec_peek(&p,&v)){
  for(unsigned j=0;j<v.n;j++){
   assert(!memcmp(&source[(received+j)*2],&v.l[j],4));
   assert(!memcmp(&source[(received+j)*2+1],&v.r[j],4));
  }
  received+=v.n;assert(bb_rec_ack(&p,v.session,v.seq));assert(!bb_rec_ack(&p,v.session,v.seq));
 }
}
int main(int argc,char **argv){
 assert(argc==4);
 unsigned rate=atoi(argv[2]), blackout_ms=atoi(argv[3]);
 FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);long bytes=ftell(f);assert(bytes>0&&bytes%8==0);rewind(f);
 source=malloc(bytes);assert(source);assert(fread(source,1,bytes,f)==(size_t)bytes);fclose(f);
 unsigned frames=bytes/8,overflow=0;assert(bb_rec_init(&p));assert(bb_rec_begin(&p,1));
 while(pos<frames){
  unsigned n=frames-pos<256?frames-pos:256;
  for(unsigned i=0;i<n;i++){l[i]=source[(pos+i)*2];r[i]=source[(pos+i)*2+1];}
  bb_rec_result s=bb_rec_write(&p,l,r,n);pos+=s.accepted;
  unsigned pending=atomic_load(&p.head)-atomic_load(&p.tail);if(pending>maxq)maxq=pending;
  if(s.status!=BB_REC_OK){assert(s.status==BB_REC_FULL);overflow++;break;}
  unsigned cycle=pos%(rate*3);
  if(cycle>=rate*blackout_ms/1000)drain();
 }
 bb_rec_stop(&p);drain();assert(received==pos);
 if(blackout_ms<=800)assert(!overflow&&received==frames);
 else assert(overflow&&received<frames);
 printf("rate=%u blackout=%ums frames=%u received=%u maxPublishedSlots=%u overflow=%u exact=%s\n",rate,blackout_ms,frames,received,maxq,overflow,received==pos?"yes":"no");
 free(source);
}

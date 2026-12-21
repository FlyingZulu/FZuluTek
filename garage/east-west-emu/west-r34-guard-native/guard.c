#include "guard.h"
#include <string.h>
#include <math.h>
/* Small nibble-table CRC32C (64 B constant). Detects transfer/storage errors, not
 * a proof of correct computation. Worker may compute a self-consistent bad result.
 * Use CPU0-owned input and checkpoint; only job buffer is writable by worker.
 * Real SDK barriers/termination, placement and timing remain integration gates. */
#ifndef R33_BYTE_CRC
static const uint32_t T[16]={0x00000000,0x105ec76f,0x20bd8ede,0x30e349b1,0x417b1dbc,0x5125dad3,0x61c69362,0x7198540d,0x82f63b78,0x92a8fc17,0xa24bb5a6,0xb21572c9,0xc38d26c4,0xd3d3e1ab,0xe330a81a,0xf36e6f75};
#else
static const uint32_t T[256]={
0x00000000u,0xf26b8303u,0xe13b70f7u,0x1350f3f4u,0xc79a971fu,0x35f1141cu,0x26a1e7e8u,0xd4ca64ebu,
0x8ad958cfu,0x78b2dbccu,0x6be22838u,0x9989ab3bu,0x4d43cfd0u,0xbf284cd3u,0xac78bf27u,0x5e133c24u,
0x105ec76fu,0xe235446cu,0xf165b798u,0x030e349bu,0xd7c45070u,0x25afd373u,0x36ff2087u,0xc494a384u,
0x9a879fa0u,0x68ec1ca3u,0x7bbcef57u,0x89d76c54u,0x5d1d08bfu,0xaf768bbcu,0xbc267848u,0x4e4dfb4bu,
0x20bd8edeu,0xd2d60dddu,0xc186fe29u,0x33ed7d2au,0xe72719c1u,0x154c9ac2u,0x061c6936u,0xf477ea35u,
0xaa64d611u,0x580f5512u,0x4b5fa6e6u,0xb93425e5u,0x6dfe410eu,0x9f95c20du,0x8cc531f9u,0x7eaeb2fau,
0x30e349b1u,0xc288cab2u,0xd1d83946u,0x23b3ba45u,0xf779deaeu,0x05125dadu,0x1642ae59u,0xe4292d5au,
0xba3a117eu,0x4851927du,0x5b016189u,0xa96ae28au,0x7da08661u,0x8fcb0562u,0x9c9bf696u,0x6ef07595u,
0x417b1dbcu,0xb3109ebfu,0xa0406d4bu,0x522bee48u,0x86e18aa3u,0x748a09a0u,0x67dafa54u,0x95b17957u,
0xcba24573u,0x39c9c670u,0x2a993584u,0xd8f2b687u,0x0c38d26cu,0xfe53516fu,0xed03a29bu,0x1f682198u,
0x5125dad3u,0xa34e59d0u,0xb01eaa24u,0x42752927u,0x96bf4dccu,0x64d4cecfu,0x77843d3bu,0x85efbe38u,
0xdbfc821cu,0x2997011fu,0x3ac7f2ebu,0xc8ac71e8u,0x1c661503u,0xee0d9600u,0xfd5d65f4u,0x0f36e6f7u,
0x61c69362u,0x93ad1061u,0x80fde395u,0x72966096u,0xa65c047du,0x5437877eu,0x4767748au,0xb50cf789u,
0xeb1fcbadu,0x197448aeu,0x0a24bb5au,0xf84f3859u,0x2c855cb2u,0xdeeedfb1u,0xcdbe2c45u,0x3fd5af46u,
0x7198540du,0x83f3d70eu,0x90a324fau,0x62c8a7f9u,0xb602c312u,0x44694011u,0x5739b3e5u,0xa55230e6u,
0xfb410cc2u,0x092a8fc1u,0x1a7a7c35u,0xe811ff36u,0x3cdb9bddu,0xceb018deu,0xdde0eb2au,0x2f8b6829u,
0x82f63b78u,0x709db87bu,0x63cd4b8fu,0x91a6c88cu,0x456cac67u,0xb7072f64u,0xa457dc90u,0x563c5f93u,
0x082f63b7u,0xfa44e0b4u,0xe9141340u,0x1b7f9043u,0xcfb5f4a8u,0x3dde77abu,0x2e8e845fu,0xdce5075cu,
0x92a8fc17u,0x60c37f14u,0x73938ce0u,0x81f80fe3u,0x55326b08u,0xa759e80bu,0xb4091bffu,0x466298fcu,
0x1871a4d8u,0xea1a27dbu,0xf94ad42fu,0x0b21572cu,0xdfeb33c7u,0x2d80b0c4u,0x3ed04330u,0xccbbc033u,
0xa24bb5a6u,0x502036a5u,0x4370c551u,0xb11b4652u,0x65d122b9u,0x97baa1bau,0x84ea524eu,0x7681d14du,
0x2892ed69u,0xdaf96e6au,0xc9a99d9eu,0x3bc21e9du,0xef087a76u,0x1d63f975u,0x0e330a81u,0xfc588982u,
0xb21572c9u,0x407ef1cau,0x532e023eu,0xa145813du,0x758fe5d6u,0x87e466d5u,0x94b49521u,0x66df1622u,
0x38cc2a06u,0xcaa7a905u,0xd9f75af1u,0x2b9cd9f2u,0xff56bd19u,0x0d3d3e1au,0x1e6dcdeeu,0xec064eedu,
0xc38d26c4u,0x31e6a5c7u,0x22b65633u,0xd0ddd530u,0x0417b1dbu,0xf67c32d8u,0xe52cc12cu,0x1747422fu,
0x49547e0bu,0xbb3ffd08u,0xa86f0efcu,0x5a048dffu,0x8ecee914u,0x7ca56a17u,0x6ff599e3u,0x9d9e1ae0u,
0xd3d3e1abu,0x21b862a8u,0x32e8915cu,0xc083125fu,0x144976b4u,0xe622f5b7u,0xf5720643u,0x07198540u,
0x590ab964u,0xab613a67u,0xb831c993u,0x4a5a4a90u,0x9e902e7bu,0x6cfbad78u,0x7fab5e8cu,0x8dc0dd8fu,
0xe330a81au,0x115b2b19u,0x020bd8edu,0xf0605beeu,0x24aa3f05u,0xd6c1bc06u,0xc5914ff2u,0x37faccf1u,
0x69e9f0d5u,0x9b8273d6u,0x88d28022u,0x7ab90321u,0xae7367cau,0x5c18e4c9u,0x4f48173du,0xbd23943eu,
0xf36e6f75u,0x0105ec76u,0x12551f82u,0xe03e9c81u,0x34f4f86au,0xc69f7b69u,0xd5cf889du,0x27a40b9eu,
0x79b737bau,0x8bdcb4b9u,0x988c474du,0x6ae7c44eu,0xbe2da0a5u,0x4c4623a6u,0x5f16d052u,0xad7d5351u};
#endif
static uint32_t crc(uint32_t c,const void *p,size_t n){
 const unsigned char *b=p;for(size_t i=0;i<n;i++){
#ifdef R33_BYTE_CRC
 c=(c>>8)^T[(c^b[i])&255u];
#else
 c^=b[i];c=(c>>4)^T[c&15];c=(c>>4)^T[c&15];
#endif
 }return c;
}
static uint32_t sum(const void*p,size_t n){return ~crc(~0u,p,n);}
uint32_t r33_seal(const r33_job*j){
 if(!j->nin||j->nin>R33_N)return 0;
 uint32_t c=crc(~0u,&j->seq,4);c=crc(c,&j->nin,4);c=crc(c,&j->input_crc,4);c=crc(c,&j->prior_crc,4);
 c=crc(c,&j->state,sizeof j->state);c=crc(c,j->l,j->nin*sizeof(float));c=crc(c,j->r,j->nin*sizeof(float));return ~c;
}
static int initpb(pb24 *s,unsigned type){
 pb_config cfg;memset(&cfg,0,sizeof cfg);cfg.type=type;cfg.rate=44100;cfg.count=4;cfg.bpm=120;cfg.fbhead=2;cfg.drive=35;cfg.shape=50;
 for(unsigned i=0;i<4;i++)cfg.value[i]=60;
 return pb24_bytes(&cfg)==0&&pb24_init(s,&cfg,NULL,0);
}
static int zero_pool(const pb24 *s,unsigned type){
 if(s->line_count||s->p.type!=type||s->p.rate!=44100)return 0;
 for(unsigned i=0;i<14;i++)if(s->lines[i].data||s->lines[i].len||s->lines[i].at)return 0;
 return 1;
}
static int no_pool(const r33_state*s){return zero_pool(&s->multi,PB_MULTI)&&zero_pool(&s->pulse,PB_PULSE);}
int r33_can_offload(const r33_guard*g){return g->healthy&&g->record_ok&&!g->quarantined;}
/* No assumed cost: caller must supply a validated worst-case exclusive bound. */
int r33_replay_fits(uint32_t elapsed,uint32_t deadline,uint32_t replay_bound,uint32_t reserve){
 return deadline>elapsed&&replay_bound>0&&reserve<=deadline-elapsed&&replay_bound<=deadline-elapsed-reserve;
}
int r33_init(r33_guard*g){
 memset(g,0,sizeof *g);g->healthy=g->record_ok=1;return r36_ring_init(&g->committed.ring,44100,180,0,.25f,.6f)&&initpb(&g->committed.multi,PB_MULTI)&&initpb(&g->committed.pulse,PB_PULSE)&&no_pool(&g->committed);
}
int r33_submit(r33_guard*g,const uint8_t*pcm,unsigned n){
 if(g->armed||g->quarantined||!g->record_ok||!n||n>R33_N||g->next==UINT32_MAX||!no_pool(&g->committed))return 0;
 g->armed=1;g->expected_n=n;g->job.seq=++g->next;g->job.nin=n;g->job.seal=g->job.complete=0;
 memcpy(&g->job.state,&g->committed,sizeof g->committed);
 memcpy(g->job.pcm,pcm,4*n);
 g->expected_input=g->job.input_crc=sum(pcm,4*n);
 g->expected_prior=g->job.prior_crc=sum(&g->committed,sizeof g->committed);
 return 1;
}
static int32_t pcm16(const uint8_t*p){unsigned u=p[0]|(unsigned)p[1]<<8;return u>=32768?(int32_t)u-65536:(int32_t)u;}
int r33_render(r33_job*j){
 unsigned n=j->nin;j->complete=0;
 if(!n||n>R33_N||!no_pool(&j->state)||sum(j->pcm,4*n)!=j->input_crc||sum(&j->state,sizeof j->state)!=j->prior_crc)return 0;
 for(unsigned i=0;i<n;i++){j->l[i]=pcm16(j->pcm+4*i)*(1.f/32768.f);j->r[i]=pcm16(j->pcm+4*i+2)*(1.f/32768.f);}
 r36_ring_process(&j->state.ring,j->l,j->r,j->l,j->r,n);
 if(!pb24_process(&j->state.multi,j->l,j->r,j->l,j->r,0,n)||!pb24_process(&j->state.pulse,j->l,j->r,j->l,j->r,0,n))return 0;
 j->seal=r33_seal(j);j->complete=j->seq;return 1;
}
static int checked(r33_guard*g,unsigned n){
 r33_job*j=&g->job;
 if(j->complete!=g->next||j->seq!=g->next||j->nin!=n||j->input_crc!=g->expected_input||j->prior_crc!=g->expected_prior||sum(j->pcm,4*n)!=g->expected_input||!no_pool(&j->state)||j->seal!=r33_seal(j))return 0;
 if(memcmp(&j->state.multi.p,&g->committed.multi.p,sizeof(pb_config))||memcmp(&j->state.pulse.p,&g->committed.pulse.p,sizeof(pb_config)))return 0;
 for(unsigned i=0;i<n;i++)if(!isfinite(j->l[i])||!isfinite(j->r[i])||fabsf(j->l[i])>64.f||fabsf(j->r[i])>64.f)return 0;
 return 1;
}
int r33_join(r33_guard*g,const uint8_t*pcm,unsigned n,int joined,int replay_budget,float*l,float*r){
 if(!g->armed)return R33_REFUSE;
 /* Timeout alone does not grant ownership. Never inspect, restore or reuse live job. */
 if(!joined){g->healthy=0;g->record_ok=0;g->quarantined=1;return R33_REFUSE;}
 g->armed=0;
 if(g->quarantined||!g->record_ok)return R33_REFUSE;
 if(!n||n>R33_N||n!=g->expected_n){g->healthy=g->record_ok=0;return R33_REFUSE;}
 if(sum(pcm,4*n)!=g->expected_input||sum(&g->committed,sizeof g->committed)!=g->expected_prior){g->healthy=g->record_ok=0;return R33_REFUSE;}
 int replay=0;
 if(!checked(g,n)){
  g->healthy=0;
  if(!replay_budget){g->record_ok=0;return R33_REFUSE;}
  g->job.seq=g->next;g->job.nin=n;g->job.input_crc=g->expected_input;g->job.prior_crc=g->expected_prior;
  memcpy(&g->job.state,&g->committed,sizeof g->committed);memcpy(g->job.pcm,pcm,4*n);
  if(!r33_render(&g->job)||!checked(g,n)){g->record_ok=0;return R33_REFUSE;}replay=1;
 }
 memcpy(&g->committed,&g->job.state,sizeof g->committed);memcpy(l,g->job.l,n*sizeof(float));memcpy(r,g->job.r,n*sizeof(float));
 return replay?R33_REPLAY:R33_ACCEPT;
}

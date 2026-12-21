"""Generate fixed 3+3, whole-279-frame probe from the proven R36 matrix source.
No candidate donor changes. Chunk size is 16/32/64/128/279 within callback."""
import pathlib,sys
p=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2]);s=p.read_text()
a=s.index('enum{MAXN=128');b=s.index('static void maxu(',a)
s=s[:a]+'''enum{BLOCK=279, MAXN=279, CASES=10, RUNS=12, FIELDS=20};
static const unsigned sizes[5]={16,32,64,128,279};
typedef struct {pair amplitude,current,previous;} lane;
typedef struct {float sustain,brightness,input;uint32_t driven;} control;
typedef struct {
 uint32_t generation,n,split,note,offset;
 lane l[3];
 pair term[MAXN][3];
} modal_job;
static modal_job job;
static lane own[3];
static control ctrl[BLOCK];
static pair subtotal[MAXN];
static float reference[BLOCK],result[BLOCK];
static west_voice ref;
static unsigned ci,iteration,stage,seq;
static volatile uint32_t complete,worker_ticks,worker_core;
volatile uint32_t r36_rows[CASES][FIELDS];
volatile uint32_t r36_done,r36_error,r36_samples,r36_jobs,r36_state_checks,r36_core2_on,r36_abort,r36_total_callbacks;
'''+s[b:]
s=s.replace('job.split<1||job.split>5||job.note>=128','job.split!=3||job.note>=128||job.offset>BLOCK-job.n')
s=s.replace('job.note,m,ctrl[i]);','job.note,m,ctrl[job.offset+i]);',1)
a=s.index('void probe_step(void){')
s=s[:a]+'''void probe_step(void){
 if(r36_done||r36_abort)return;
 r36_core2_on=plat_cpu2_on();if(!r36_core2_on)return;
 r36_total_callbacks++;
 unsigned chunk=sizes[ci/2],split=3,driven=ci%2;
 volatile uint32_t*r=r36_rows[ci];
 r[0]=split;r[1]=chunk;r[2]=driven;
 uint32_t all=plat_ticks24();
 if(!stage){
  uint32_t t=plat_ticks24();
  if(iteration%4==0){
   unsigned note=36+(ci*11u+iteration*3u)%67u;strike(&ref,(int)note);
   for(unsigned m=0;m<split;m++)own[m]=loadlane(&ref,m);
   for(unsigned m=split;m<6;m++)job.l[m-split]=loadlane(&ref,m);
  }
  for(unsigned i=0;i<BLOCK;i++){
   unsigned x=iteration*BLOCK+i+ci*193u;
   ctrl[i]=(control){.36f*((x*3u+ci*61u)%201u)/200.f,((x*17u+ci*23u)%997u)/996.f,(float)((int)((x*61u+ci*73u)%32749u)-16374)/16374.f,driven};
  }
  maxu(&r[14],plat_ticks24()-t);
  t=plat_ticks24();
  for(unsigned i=0;i<BLOCK;i++)reference[i]=modal(&ref,ctrl[i].sustain,ctrl[i].brightness,ctrl[i].input,ctrl[i].driven!=0);
  uint32_t dt=plat_ticks24()-t;maxu(&r[3],dt);r[5]+=dt;stage=1;
  maxu(&r[15],plat_ticks24()-all);return;
 }
 uint32_t t0=plat_ticks24(),submit=0,local=0,wait=0,reduce=0;
 for(unsigned offset=0;offset<BLOCK;offset+=chunk){
  unsigned n=BLOCK-offset<chunk?BLOCK-offset:chunk;
  uint32_t t=plat_ticks24();
  job.generation=++seq;job.n=n;job.split=split;job.note=(unsigned)ref.modalNote;job.offset=offset;
  complete=0;worker_core=0;worker_ticks=0;
  plat_cpu2_sync();
  if(!plat_cpu2_run(worker,seq)){error();return;}
  uint32_t s=plat_ticks24();submit+=s-t;
  for(unsigned i=0;i<n;i++){pair a=scalar(0.f);for(unsigned m=0;m<split;m++)a=plus(a,step(&own[m],job.note,m,ctrl[offset+i]));subtotal[i]=a;}
  uint32_t u=plat_ticks24();local+=u-s;
  if(plat_cpu2_wait()!=0){error();return;}
  plat_cpu2_sync();uint32_t v=plat_ticks24();wait+=v-u;
  if(complete!=seq||worker_core!=1u||job.n!=n||job.split!=split||job.offset!=offset||job.note!=(unsigned)ref.modalNote){error();return;}
  maxu(&r[10],worker_ticks);
  for(unsigned i=0;i<n;i++){pair a=subtotal[i];for(unsigned m=split;m<6;m++)a=plus(a,job.term[i][m-split]);result[offset+i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}
  reduce+=plat_ticks24()-v;r36_jobs++;
 }
 uint32_t w=plat_ticks24(),dt=w-t0;maxu(&r[4],dt);r[6]+=dt;maxu(&r[7],submit);maxu(&r[8],local);maxu(&r[9],wait);maxu(&r[11],reduce);
 for(unsigned i=0;i<BLOCK;i++)if(word(result[i])!=word(reference[i])){error();return;}
 for(unsigned m=0;m<6;m++){if(!eqlane(m<split?own[m]:job.l[m-split],loadlane(&ref,m))){error();return;}r36_state_checks++;}
 maxu(&r[12],plat_ticks24()-w);maxu(&r[16],plat_ticks24()-all);r[13]++;r36_samples+=BLOCK;
 r[17]=sizeof job;r[18]=sizeof ctrl+sizeof subtotal+sizeof own+sizeof result+sizeof reference;r[19]=sizeof ref;
 stage=0;if(++iteration==RUNS){iteration=0;if(++ci==CASES)r36_done=1;}
}
#ifdef R36_HOST
int main(void){probe_init();while(!r36_done&&!r36_abort)probe_step();assert(r36_done&&r36_error==0&&r36_jobs==864&&r36_samples==33480);printf("Host compensated block 279 exact %u floats, %u lane-state checks, %u chunk jobs (sequential fake core; no timing claim)\\n",r36_samples,r36_state_checks,r36_jobs);}
#endif
'''
out.write_text(s)

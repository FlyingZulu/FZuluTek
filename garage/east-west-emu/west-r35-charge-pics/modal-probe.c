/* Host-only independence probe of the exact historical WEST 0021 donor.
   Include original C to call its static modal/strike, then compare the
   extracted recurrence in disjoint lane states. NO changes to donor.
   Not a candidate for Pi32v2 (binary64) and not a full voice render. */
#include "west_voice.c"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
enum { N=256, M=6 };
typedef struct { double current,previous,feedback,decay,drive,amplitude; } lane;
typedef struct {float sustain,brightness,input;uint32_t driven;} control;
static lane load_lane(const west_voice*v,int m){
 return (lane){v->modeCurrent[m],v->modePrevious[m],v->modeFeedback[m],v->modeDecay[m],v->modeDrive[m],v->modeAmplitude[m]};
}
static double term(lane*v, int m,control p){
 double floor=p.sustain*levels[m];
 v->amplitude=floor+(v->amplitude-floor)*v->decay;
 double color=.88+p.brightness*m*.53;
 double product=color*v->amplitude*v->current;
 double next=v->feedback*v->current-v->previous;
 if(p.driven){double pole=.995;next=pole*(v->feedback*v->current-pole*v->previous)+.01*p.input*v->drive;}
 v->previous=v->current;v->current=fabs(next)<1e-20f?0:next;
 return product;
}
static void same(lane a,lane b){
 assert(a.current==b.current&&a.previous==b.previous&&a.feedback==b.feedback&&a.decay==b.decay&&a.drive==b.drive&&a.amplitude==b.amplitude);
 assert(!memcmp(&a,&b,sizeof a));
}
static uint64_t compared,grouped_diff_double,grouped_diff_float;
static control ctrl[N];
static double cpu0[N],worker[M-1][N];
static float reference[N];
static void one(int split,int step,int scen){
 west_voice v;west_init(&v);lane l[M];
 for(unsigned b=0;b<192;b++){
  if(b%31==0){v.increment=(440*pow(2,(36+(int)((b+scen*13)%67)-69)/12.0))/RATE;strike(&v);for(int m=0;m<M;m++)l[m]=load_lane(&v,m);}
  for(int off=0;off<N;off+=step){
   unsigned n=(unsigned)(N-off<step?N-off:step);
   for(unsigned i=0;i<n;i++){
    unsigned idx=b*N+off+i;
    ctrl[i]=(control){.36f*((idx*3u+scen*61u)%201u)/200.f,((idx*17u+scen*23u)%997u)/996.f,(float)((int)((idx*61u+scen*73u)%32749u)-16374)/16374.f,(uint32_t)(scen%2||b%3==0)};
    reference[i]=modal(&v,ctrl[i].sustain,ctrl[i].brightness,ctrl[i].input,ctrl[i].driven!=0);
   }
   /* In product, a worker must own separate checked state + input for its
      lanes. Here sequential passes simulate independent block transforms. */
   for(unsigned i=0;i<n;i++){double s=0;for(int m=0;m<split;m++)s+=term(&l[m],m,ctrl[i]);cpu0[i]=s;}
   for(int m=split;m<M;m++)for(unsigned i=0;i<n;i++)worker[m-split][i]=term(&l[m],m,ctrl[i]);
   for(unsigned i=0;i<n;i++){
    double s=cpu0[i],wrong=0;
    for(int m=split;m<M;m++){s+=worker[m-split][i];wrong+=worker[m-split][i];}
    float y=(float)(s*1.04);assert(!memcmp(&y,&reference[i],sizeof y));
    double grouped=cpu0[i]+wrong;float gy=(float)(grouped*1.04);
    grouped_diff_double+=memcmp(&s,&grouped,sizeof s)!=0;
    grouped_diff_float+=memcmp(&gy,&y,sizeof y)!=0;
    compared++;
   }
   for(int m=0;m<M;m++)same(l[m],load_lane(&v,m));
  }
 }
}
int main(void){
 static const int steps[]={16,32,64,128,256};
 for(int split=1;split<6;split++)for(unsigned j=0;j<sizeof steps/sizeof *steps;j++)for(int scen=0;scen<8;scen++)one(split,steps[j],scen);
 printf("historical modal: %llu float samples bit-exact and all six lane states byte-exact at chunk boundaries; 5 splits x 5 sizes x 8 scenarios x 192 blocks\n",(unsigned long long)compared);
 printf("incorrect pre-sum of worker group differs on %llu double sums and %llu float outputs (current corpus); preserve ordered terms even if float hides the difference\n",(unsigned long long)grouped_diff_double,(unsigned long long)grouped_diff_float);
 printf("lane=%zu B, control=%zu B; probe buffers=%zu B; 3/3 working-vector budget 3/3: for each frame %zu B controls + %zu B CPU0 subtotal + %zu B CPU2 terms; excludes state/guard/SDK\n",sizeof(lane),sizeof(control),sizeof ctrl+sizeof cpu0+sizeof worker+sizeof reference,sizeof(control),sizeof(double),3*sizeof(double));
}

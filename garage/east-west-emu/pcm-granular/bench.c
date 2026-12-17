/* SPDX-License-Identifier: GPL-3.0-or-later
 * Host-only benchmark of Garage's historical shared four-grain reader.
 * USER mu8 is a bench-only port, see run.py. Not firmware. */
#define _POSIX_C_SOURCE 200809L
#include "pcm_source.h"
#include <assert.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define RATE 48000
#define BLOCK 128
#define NREP 5
#define BLOCKS 375
#define USER_MU8 3u
typedef struct { unsigned char *data; size_t bytes; int codec,rate,frames; } payload;
typedef struct { west_sample s; int16_t *cache; size_t cache_bytes; double init_us; } reader;
static volatile double sink;
static double micros(clockid_t type){
    struct timespec t; assert(clock_gettime(type,&t)==0);
    return 1e6*t.tv_sec+t.tv_nsec/1000.;
}
static uint32_t le32(const unsigned char *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static payload load(const char *path){
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned char h[16]; assert(fread(h,1,16,f)==16&&!memcmp(h,"ZPCM",4));
    payload p={.codec=h[4],.rate=(int)le32(h+8),.frames=(int)le32(h+12)};
    assert(p.codec==0||p.codec==1);
    assert(p.rate==RATE||p.rate==32000||p.rate==16000);
    assert(p.frames==6*p.rate);
    p.bytes=(size_t)p.frames*(p.codec?1:2);
    p.data=malloc(p.bytes); assert(p.data);
    assert(fread(p.data,1,p.bytes,f)==p.bytes&&fgetc(f)==EOF);
    fclose(f); return p;
}
static int16_t raw_at(const payload *p,int i){
    assert(i>=0&&i<p->frames);
    if(p->codec) return zpcm_decode[128+(int)(int8_t)p->data[i]];
    int u=(int)p->data[2*i]+256*(int)p->data[2*i+1];
    return (int16_t)(u>=32768?u-65536:u);
}
static void fill_cache(const payload *p,reader *r,int mode){
    for(int i=0;i<r->s.frames;i++){
        if(mode==1) r->cache[i]=raw_at(p,i);
        else {
            /* Linear conversion baseline, wrap/edge handling remains with donor.
             * Not the high-quality polyphase SRC of the earlier listening bench. */
            int64_t phase=(int64_t)i*p->rate;
            int k=(int)(phase/RATE),j=k+1<p->frames?k+1:k;
            float t=(float)(phase%RATE)/RATE;
            int a=raw_at(p,k),b=raw_at(p,j);
            r->cache[i]=(int16_t)lrintf(a+t*(b-a));
        }
    }
}
static reader prepare(const payload *p,int mode){
    reader r={0};
    r.s=(west_sample){.pcm=(const int16_t*)p->data,.frames=p->frames,.rate=p->rate,.bank_kind=p->codec?USER_MU8:ZULU_CAPTURE};
    if(!mode) return r;
    r.s.rate=mode==1?p->rate:RATE;
    r.s.frames=6*r.s.rate; r.s.bank_kind=ZULU_CAPTURE;
    r.cache_bytes=(size_t)r.s.frames*sizeof(int16_t);
    r.cache=malloc(r.cache_bytes); assert(r.cache); r.s.pcm=r.cache;
    double m[9];
    for(int j=0;j<9;j++){
        double t=micros(CLOCK_THREAD_CPUTIME_ID);
        fill_cache(p,&r,mode);
        m[j]=micros(CLOCK_THREAD_CPUTIME_ID)-t;
        sink+=r.cache[(j*10007)%r.s.frames];
    }
    for(int j=0;j<9;j++)for(int k=j+1;k<9;k++)if(m[k]<m[j]){double z=m[j];m[j]=m[k];m[k]=z;}
    r.init_us=m[4];
    return r;
}
static int cmp(const void *a,const void *b){
    double x=*(const double*)a,y=*(const double*)b;return (x>y)-(x<y);
}
static uint64_t hash_float(uint64_t h,float f){
    uint32_t bits; memcpy(&bits,&f,4); return (h^bits)*UINT64_C(1099511628211);
}
static void exact_native(const payload *p, const reader *a,const reader *b){
    assert(a->s.frames==b->s.frames&&a->s.rate==b->s.rate);
    for(int i=0;i<p->frames;i++){
        assert(zulu_sample_frame(&a->s,i)==raw_at(p,i));
        assert(zulu_sample_frame(&b->s,i)==raw_at(p,i));
    }
    for(int direction=0;direction<2;direction++){
        west_grain x={.random=12345},y=x;
        zulu_sample_begin(&x,&a->s,.38f);zulu_sample_begin(&y,&b->s,.38f);
        zulu_sample_window(&x,.38f,.43f);zulu_sample_window(&y,.38f,.43f);
        for(int i=0;i<96000;i++){
            float v=zulu_sample_play(&x,false,direction,1.37f,.38f,1440,.75f,1);
            float w=zulu_sample_play(&y,false,direction,1.37f,.38f,1440,.75f,1);
            assert(isfinite(v)&&memcmp(&v,&w,sizeof v)==0);
        }
    }
}
typedef struct { int voices,full,fm;const char *name; } scenario;
static const scenario cases[]={{1,0,0,"grain1"},{4,0,0,"grain4"},{8,0,0,"grain8"},{4,1,0,"west4"},{4,1,1,"westFM4"}};
static void render_bench(const char *profile,const char *strategy,const west_sample *s,size_t stored,size_t cache,double init,const scenario *sc){
    /* All readers can access different parts/pitches/directions of one immutable sample.
     * Each voice has its own state; no per-voice PCM copy. */
    const int n=sc->voices;
    west_grain *g=sc->full?NULL:calloc(n,sizeof *g);
    west_voice *v=sc->full?calloc(n,sizeof *v):NULL;
    west_params *p=sc->full?calloc(n,sizeof *p):NULL;
    float *out=malloc(BLOCK*sizeof *out);
    int16_t *tmp=sc->full?malloc(BLOCK*sizeof *tmp):NULL;
    assert(out&&(sc->full?(v&&p&&tmp):g!=NULL));
    double cpu[NREP],p95[NREP],worst=0,mag=0;
    uint64_t signature=0;
    int late=0;
    for(int rep=-1;rep<NREP;rep++){
        for(int k=0;k<n;k++){
            float pos=.1f+.8f*(k+.5f)/n;
            if(sc->full){
                west_init(&v[k]);
                p[k]=(west_params){.note=48+5*k,.mode=sc->fm?WEST_FM:WEST_GRANULAR,
                    .gateMode=WEST_LPG,.compression=1,.grainMs=30,.releaseControl=70,
                    .amount=.15f,.decaySeconds=.5f,.harmonics=.1f,.fmRatio=1.5f,.fmDepth=.4f,
                    .fmMix=.25f,.attackMs=4,.grainPosition=pos,.grainSpread=.8f,.grainMix=1.f,
                    .grainWindow=.67f,.lpg=1.f,.reverseCarrier=(k%2)!=0,
                    .reverseModulator=(k%2)==0,.captured=s,.fmCapture=sc->fm?s:NULL};
            }else{
                g[k]=(west_grain){.random=(uint32_t)(12345+17*k)};
                zulu_sample_begin(&g[k],s,pos);zulu_sample_window(&g[k],pos,.67f);
            }
        }
        double wall[BLOCKS],cpu_total=0,sum=0;
        uint64_t h=UINT64_C(1469598103934665603);
        for(int b=0;b<BLOCKS;b++){
            double t=micros(CLOCK_THREAD_CPUTIME_ID),w=micros(CLOCK_MONOTONIC);
            memset(out,0,BLOCK*sizeof *out);
            if(sc->full){
                for(int k=0;k<n;k++){
                    west_render(&v[k],tmp,BLOCK,&p[k]);
                    for(int i=0;i<BLOCK;i++) out[i]+=tmp[i]/(32768.f*n);
                }
            }else{
                for(int k=0;k<n;k++){
                    float pos=.1f+.8f*(k+.5f)/n,pitch=.5f+.25f*k;
                    for(int i=0;i<BLOCK;i++)
                        out[i]+=zulu_sample_play(&g[k],false,k%2,pitch,pos,1440,.8f,1.f)/n;
                }
            }
            wall[b]=micros(CLOCK_MONOTONIC)-w;cpu_total+=micros(CLOCK_THREAD_CPUTIME_ID)-t;
            /* Instrumentation outside timed render: inspect every sample and prevent DCE. */
            for(int i=0;i<BLOCK;i++){assert(isfinite(out[i])&&fabsf(out[i])<=1.f);sum+=out[i]*(double)out[i];h=hash_float(h,out[i]);}
        }
        assert(sum>1e-8);
        if(rep>=0){
            if(rep==0){signature=h;mag=sqrt(sum/(BLOCKS*BLOCK));}else assert(h==signature);
            cpu[rep]=cpu_total/(BLOCKS*BLOCK);
            for(int b=0;b<BLOCKS;b++){if(wall[b]>worst)worst=wall[b];if(wall[b]>1e6*BLOCK/RATE)late++;}
            qsort(wall,BLOCKS,sizeof *wall,cmp);p95[rep]=wall[(BLOCKS*95+99)/100-1];
        }
    }
    qsort(cpu,NREP,sizeof *cpu,cmp);qsort(p95,NREP,sizeof *p95,cmp);
    size_t state=(sc->full?(sizeof *v+sizeof *p):sizeof *g)*(size_t)n+BLOCK*sizeof *out+(sc->full?BLOCK*sizeof *tmp:0);
    /* stored excludes header (counted separately in JSON); source descriptor and
     * per-reader state/mix scratch counted; actual call stack/allocator overhead not. */
    printf("%s,%s,%s,%d,%d,%d,%d,%zu,%zu,%zu,%zu,%.3f,%.6f,%.6f,%.6f,%.3f,%.3f,%d,%.8f,%016" PRIx64 "\n",
      profile,strategy,sc->name,n,n*(sc->fm?2:1),s->rate,s->frames,stored,cache,state,sizeof *s,init,
      cpu[NREP/2]*1000,cpu[0]*1000,cpu[NREP-1]*1000,p95[NREP/2],worst,late,mag,signature);
    fflush(stdout);free(g);free(v);free(p);free(out);free(tmp);
}
int main(int argc,char **argv){
    assert(argc==5);
    int rotation=atoi(argv[4]);assert(rotation>=0&&rotation<3);
    /* x86/ARM little-endian premise of direct PCM16 pointer. */
    const uint16_t endian=1;assert(*(const unsigned char*)&endian==1);
    puts("profile,strategy,scenario,voices,readers,native_hz,frames,payload_B,cache_B,state_scratch_B,descriptor_B,prepare_cpu_us,render_ns_frame_median,render_ns_frame_min,render_ns_frame_max,block_wall_p95_us,block_wall_max_us,late_blocks,rms,hash");
    const char *names[]={"normal","eco","lofi"};
    for(int q=0;q<3;q++){
        int i=(q+rotation)%3;
        payload p=load(argv[i+1]);
        assert(p.rate==(i==0?48000:i==1?32000:16000)&&p.codec==(i!=0));
        for(int mm=0;mm<(i?3:1);mm++){
            int mode=i?(mm+rotation)%3:0;
            reader r=prepare(&p,mode);
            if(mode==1){reader direct=prepare(&p,0);exact_native(&p,&direct,&r);}
            const char *names_mode[]={"direct","native16","expand48"};
            for(size_t j=0;j<sizeof cases/sizeof *cases;j++)
                render_bench(names[i],names_mode[mode],&r.s,p.bytes,r.cache_bytes,r.init_us,&cases[j]);
            free(r.cache);
        }
        free(p.data);
    }
    const west_sample *bank=zulu_sample_select("w13",ZULU_GRAIN);
    assert(bank&&bank->frames==1600&&bank->rate==16000);
    for(size_t j=0;j<sizeof cases/sizeof *cases;j++)render_bench("factory_w13","bank",bank,1600,0,0,&cases[j]);
    fprintf(stderr,"PASS direct mu8 == decoded native int16 for every frame and 2x96000 granular frames/profile; deterministic, finite, non-silent renders; grain state %zu B, WEST voice %zu B, params %zu B, shared LUT %zu B\n",sizeof(west_grain),sizeof(west_voice),sizeof(west_params),sizeof zpcm_decode);
    return 0;
}

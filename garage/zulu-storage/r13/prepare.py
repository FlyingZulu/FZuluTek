import pathlib,sys,shutil
root=pathlib.Path(sys.argv[1]); donors=pathlib.Path(sys.argv[2]); active=int(sys.argv[3]); stall=int(sys.argv[4]); phase=int(sys.argv[5])
for f in ('zulu_fly.c','zulu_fly.h'): shutil.copyfile(donors/f,root/'east'/f)
p=root/'app.c'; s=p.read_text().replace('#define R11_STALL 0u',f'#define R11_STALL {stall}u').replace('phase>=900u',f'phase>={phase}u').replace('phase<900u+R11_STALL',f'phase<{phase}u+R11_STALL').replace('139319u','139264u'); p.write_text(s)
p=root/'east/bench.c'; s=p.read_text().replace('#include "bench.h"','#include "bench.h"\n#include "zulu_fly.h"\n#include "plat.h"\n#include <string.h>\n#define R13_ACTIVE '+str(active)+'\n')
s=s.replace('static unsigned seq;', '''static unsigned seq;
#define W 5512u
#define POS 64u
static float window[W] PLAT_POOL;
static zf_position pos[POS] PLAT_POOL;
static zf_state fly;
static zf_window prep;
static float out[256];
static zf_event events[6];
volatile uint32_t r13_peak,r13_off,r13_wet,r13_errors,r13_audiohash=2166136261u,r13_poshash=2166136261u,r13_dryhash=2166136261u;
static uint32_t hashf(uint32_t h,float f){union{float f;uint32_t u;}v;v.f=f;return (h^v.u)*16777619u;}
static void fly_init(void){
 for(unsigned i=0;i<W;i++)window[i]=(float)((int32_t)((i*7919u)%60001u)-30000)/32768.f;
 for(unsigned i=0;i<POS;i++)pos[i]=(zf_position){i*(W-1)/(POS-1),(float)((i*29)%97)/96.f};
 zf_window w={.audio=window,.position=pos,.begin=0,.frames=W,.capacity=W,.base=W-77,.positions=POS,.fade=221,.rate=44100,.revision=1,.kit=2,.format=ZF_F32,.lanes=1};
 if(!zf_prepare(&prep,&w,sizeof window+sizeof pos)||!zf_init(&fly,1,2,W,44100,ZF_F32,1)||!zf_bind(&fly,&prep))r13_errors++;
}
static void fly_render(unsigned n){
 uint32_t a=plat_ticks24();
 unsigned k=(seq-1)%240;
 if(R13_ACTIVE&&k==0&&!zf_set(&fly,1,2,1,.73f,120))r13_errors++;
 if(R13_ACTIVE&&k==220&&!zf_set(&fly,1,2,0,0,120))r13_errors++;
 for(unsigned j=0;j<6;j++)events[j]=(zf_event){j*44,(float)(seq%90)/89.f,0};
 if(!zf_process(&fly,1,2,fly.next,e,out,n,events,6))r13_errors++;
 unsigned z=plat_ticks24()-a;if(z>r13_peak)r13_peak=z;
 if(!R13_ACTIVE||k>220){if(memcmp(e,out,n*sizeof(float)))r13_errors++;else r13_off++;}
 else r13_wet++;
 /* Sparse hash to keep measurement overhead bounded; OFF full comparison. */
 r13_dryhash=hashf(r13_dryhash,e[0]);r13_audiohash=hashf(r13_audiohash,out[0]);
 for(unsigned j=0;j<6;j++){if(!__builtin_isfinite(events[j].effective))r13_errors++;r13_poshash=hashf(r13_poshash,events[j].effective);}
 for(unsigned i=0;i<n;i++)if(!__builtin_isfinite(out[i]))r13_errors++;
}''').replace('seq=0;','seq=0;fly_init();').replace(' return 1;',' fly_render(n);\n return 1;')
p.write_text(s)

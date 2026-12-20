import pathlib,sys,shutil
root=pathlib.Path(sys.argv[1]); donors=pathlib.Path(sys.argv[2])
for f in ('cadence.c','cadence.h','cadence_table.h'): shutil.copyfile(donors/f,root/'east'/f)
p=root/'east/bench.c'
s=p.read_text().replace('#include "plat.h"','#include "plat.h"\n#include "cadence.h"')
s=s.replace('static unsigned seq;', '''static unsigned seq;
static west_r30_src src;
static int16_t source48[279];
static int32_t output44[256];
volatile uint32_t r13_src_peak,r13_src_errors,r13_src_clips,r13_src_in,r13_src_out,r13_src_hash=2166136261u;
static void src_render(unsigned n){
 uint32_t a=plat_ticks24();
 unsigned ni=west_r30_src_required(&src,n);
 if(!ni||ni>279){r13_src_errors++;return;}
 /* Independent synthetic 48k stream, not the WEST engine nor a preset. */
 for(unsigned i=0;i<ni;i++)source48[i]=(int16_t)(((r13_src_in+i)%96u)*400-19000);
 if(!west_r30_src_process(&src,source48,ni,output44,n))r13_src_errors++;
 unsigned z=plat_ticks24()-a;if(z>r13_src_peak)r13_src_peak=z;
 r13_src_in+=ni;r13_src_out+=n;r13_src_clips=src.clips;
 for(unsigned i=0;i<n;i++)r13_src_hash=(r13_src_hash^(uint32_t)output44[i])*16777619u;
}''').replace('seq=0;fly_init();','seq=0;fly_init();west_r30_src_reset(&src);').replace('fly_render(n);','fly_render(n);src_render(n);')
p.write_text(s)

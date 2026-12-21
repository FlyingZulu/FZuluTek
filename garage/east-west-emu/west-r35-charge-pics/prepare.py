"""Generate R35 diagnostic variants from a clean R34 budget witness copy.
Never run on canonical sources. No SDK or kernel modifications."""
import pathlib,sys
p=pathlib.Path(sys.argv[1]);mode=sys.argv[2]; trace=int(sys.argv[3])
assert mode in ('base','fast4','fast8','early4')
g=p/'dsp/guard.c'
s=g.read_text()
if mode!='base':
 a=s.index('static uint32_t T4[4][256];');b=s.index('static uint32_t sum(',a)
 nt=8 if mode=='fast8' else 4
 t=f"""static uint32_t T4[{nt}][256];
static void r34_crc_init(void){{
 for(unsigned i=0;i<256;i++){{uint32_t c=i;for(unsigned k=0;k<8;k++)c=(c>>1)^(0x82f63b78u & (0u-(c&1u)));T4[0][i]=c;}}
 for(unsigned k=1;k<{nt};k++)for(unsigned i=0;i<256;i++){{uint32_t c=T4[k-1][i];T4[k][i]=(c>>8)^T4[0][c&255u];}}
}}
static inline uint32_t step4(uint32_t c,uint32_t w){{
 uint32_t x=c^w;
 return T4[3][x&255u]^T4[2][(x>>8)&255u]^T4[1][(x>>16)&255u]^T4[0][x>>24];
}}
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
static inline uint32_t word(const unsigned char*b){{uint32_t w;__builtin_memcpy(&w,__builtin_assume_aligned(b,4),4);return w;}}
#endif
static uint32_t crc(uint32_t c,const void*p,size_t n){{
 const unsigned char*b=p;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 /* Consume the prefix once; the remaining word loop is proven aligned.
    memcpy instead of pointer type-punning. No overread. */
 while(n&&((uintptr_t)b&3u)){{c=(c>>8)^T4[0][(c^*b++)&255u];n--;}}
"""
 if nt==4:
  t+=""" while(n>=16){c=step4(c,word(b));c=step4(c,word(b+4));c=step4(c,word(b+8));c=step4(c,word(b+12));b+=16;n-=16;}
"""
 else:
  t+=""" while(n>=8){uint32_t x=c^word(b),y=word(b+4);
 c=T4[7][x&255u]^T4[6][(x>>8)&255u]^T4[5][(x>>16)&255u]^T4[4][x>>24]^T4[3][y&255u]^T4[2][(y>>8)&255u]^T4[1][(y>>16)&255u]^T4[0][y>>24];b+=8;n-=8;}
"""
 t+=""" while(n>=4){c=step4(c,word(b));b+=4;n-=4;}
#else
 while(n>=4){uint32_t w=(uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;c=step4(c,w);b+=4;n-=4;}
#endif
 while(n--){c=(c>>8)^T4[0][(c^*b++)&255u];}return c;
}
"""
 s=s[:a]+t+s[b:];g.write_text(s)
f=p/'app.c';s=f.read_text()
if mode=='early4':
 # Same data and checks, moved dispatch before dry REC push/metadata only.
 needle='r34_begin(whole_start);r32_submit(capture_pcm,n);'
 assert s.count(needle)==1
 s=s.replace(needle,'/* dispatch moved earlier; exact same PCM */')
 needle='    uint32_t water=zb_available(&storage.recorder.ring);'
 assert s.count(needle)==1
 s=s.replace(needle,'#ifndef PLAT_HOST\n    r34_begin(whole_start);r32_submit(capture_pcm,n);\n#endif\n'+needle)
 # r08_fxpeak original marker otherwise lies; set actual submit span.
 s=s.replace('r34_begin(whole_start);r32_submit(capture_pcm,n);','uint32_t r35_sub=plat_ticks24();r34_begin(whole_start);r32_submit(capture_pcm,n);uint32_t r35_d=plat_ticks24()-r35_sub;if(r35_d>r08_fxpeak)r08_fxpeak=r35_d;')
if trace:
 assert mode!='early4'
 # 4 records: first, global max, max activation (first block each 240),
 # max steady; individual phase maxima. Statically sized, no hot log.
 anchor='void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){'
 assert s.count(anchor)==1
 s=s.replace(anchor,'''#ifndef PLAT_HOST
/* Trace-only build; total includes timestamps but not final bookkeeping.
   CPU0 phases are inclusive wall intervals, never add CPU2 concurrently. */
typedef struct{uint32_t block,total,phase[6],reserve;}r35_rec;
static volatile r35_rec r35_first,r35_max,r35_activation,r35_steady;
static volatile uint32_t r35_phase_max[6],r35_phase_at[6],r35_final_peak;
static void r35_put(volatile r35_rec*d,unsigned block,unsigned total,const uint32_t*q,unsigned reserve){
 d->block=block;d->total=total;for(unsigned i=0;i<6;i++)d->phase[i]=q[i];d->reserve=reserve;
}
#endif
'''+anchor)
 s=s.replace('uint32_t whole_start=plat_ticks24();','uint32_t whole_start=plat_ticks24();uint32_t r35_t[7],r35_q[6];r35_t[0]=whole_start;')
 # timings after DRY mix/REC, dispatch, EAST/FLY, SRC, join, finalize
 s=s.replace('    uint32_t a=plat_ticks24();\n    #ifndef PLAT_HOST','    uint32_t a=plat_ticks24();\n    #ifndef PLAT_HOST\n    r35_t[1]=a;')
 s=s.replace('    a=plat_ticks24();if(!r09_east_render(n))r08_badowner++;','    a=plat_ticks24();r35_t[2]=a;if(!r09_east_render(n))r08_badowner++;r35_t[3]=plat_ticks24();')
 s=s.replace('    if(!r14_consume(n))r08_badowner++;','    if(!r14_consume(n))r08_badowner++;r35_t[4]=plat_ticks24();')
 s=s.replace('r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}\n#endif\n    z=', 'r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}\n    r35_t[5]=plat_ticks24();\n#endif\n    z=')
 needle='uint32_t whole=plat_ticks24()-whole_start;if(whole>r09_whole_peak)'
 assert s.count(needle)==1
 s=s.replace(needle,'''r35_t[6]=plat_ticks24();uint32_t whole=r35_t[6]-whole_start;
    for(unsigned q=0;q<6;q++){r35_q[q]=r35_t[q+1]-r35_t[q];if(r35_q[q]>r35_phase_max[q]){r35_phase_max[q]=r35_q[q];r35_phase_at[q]=r08_count;}}
    if(r08_count==1)r35_put(&r35_first,r08_count,whole,r35_q,reserve);
    if(whole>r35_max.total)r35_put(&r35_max,r08_count,whole,r35_q,reserve);
    if((r08_count-1)%240==0){if(whole>r35_activation.total)r35_put(&r35_activation,r08_count,whole,r35_q,reserve);}
    else if(whole>r35_steady.total)r35_put(&r35_steady,r08_count,whole,r35_q,reserve);
    uint32_t r35_final=plat_ticks24()-whole_start;if(r35_final>r35_final_peak)r35_final_peak=r35_final;
    if(whole>r09_whole_peak)''')
f.write_text(s)

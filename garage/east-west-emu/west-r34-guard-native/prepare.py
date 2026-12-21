import pathlib,sys,hashlib
p=pathlib.Path(sys.argv[1]); src=pathlib.Path(__file__).parent; mode=sys.argv[2]; fault=int(sys.argv[3]); budget=mode.endswith('-budget'); mode=mode.removesuffix('-budget') 
s=(src/'guard.c').read_text()
# target DSP local math.h declares isfinite, not fabsf. These finite bounds are logically exact.
s=s.replace('fabsf(j->l[i])>64.f||fabsf(j->r[i])>64.f','j->l[i]>64.f||j->l[i]<-64.f||j->r[i]>64.f||j->r[i]<-64.f')
assert 'fabsf(' not in s
# Static RAM polynomial tables generated at app_init, before CPU2 launch. The
# SDK source guard rightly stays active: ROM literal arrays matched its address
# range scan in the first attempts. Do not mask/disable the SDK checker.
a=s.index('#ifndef R33_BYTE_CRC');b=s.index('static uint32_t sum(',a)
if mode not in ('nibble','byte','slice4','slice4-borrow'): raise ValueError(mode)
bits=4 if mode=='nibble' else 8
nt=4 if mode.startswith('slice4') else 1
table=f"static uint32_t T4[{nt}][{1<<bits}];\n"
init=f"""static void r34_crc_init(void){{
 for(unsigned i=0;i<{1<<bits};i++){{uint32_t c=i;for(unsigned k=0;k<{bits};k++)c=(c>>1)^(0x82f63b78u & (0u-(c&1u)));T4[0][i]=c;}}
 for(unsigned k=1;k<{nt};k++)for(unsigned i=0;i<{1<<bits};i++){{uint32_t c=T4[k-1][i];T4[k][i]=(c>>{bits})^T4[0][c&{(1<<bits)-1}u];}}
}}
"""
if mode.startswith('slice4'):
 crc="""static uint32_t crc(uint32_t c,const void*p,size_t n){
 const unsigned char*b=p;
 while(n>=4){uint32_t x=c^((uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24);
 c=T4[3][x&255u]^T4[2][(x>>8)&255u]^T4[1][(x>>16)&255u]^T4[0][x>>24];
 b+=4;n-=4;}
 while(n--){c=(c>>8)^T4[0][(c^*b++)&255u];}return c;
}
"""
elif mode=='byte':
 crc="""static uint32_t crc(uint32_t c,const void*p,size_t n){const unsigned char*b=p;while(n--){c=(c>>8)^T4[0][(c^*b++)&255u];}return c;}\n"""
else:
 crc="""static uint32_t crc(uint32_t c,const void*p,size_t n){const unsigned char*b=p;while(n--){c^=*b++;c=(c>>4)^T4[0][c&15u];c=(c>>4)^T4[0][c&15u];}return c;}\n"""
s=s[:a]+table+init+crc+s[b:]
if mode=='slice4-borrow':
 # memcpy of aligned word into uint32_t is alias-safe; use byte assembly on
 # unaligned inputs, and on big-endian targets. Same reflected CRC polynomial.
 needle="while(n>=4){uint32_t x=c^((uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24);"
 assert s.count(needle)==1
 s=s.replace(needle,"""while(n>=4){uint32_t w;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 if(((uintptr_t)b&3u)==0){__builtin_memcpy(&w,__builtin_assume_aligned(b,4),4);}
 else
#endif
 {w=(uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
 uint32_t x=c^w;""")
 needle='memcpy(l,g->job.l,n*sizeof(float));memcpy(r,g->job.r,n*sizeof(float));'
 assert s.count(needle)==1
 s=s.replace(needle,'if(l&&r){'+needle+'}')

s=s.replace('memset(g,0,sizeof *g);','r34_crc_init();memset(g,0,sizeof *g);',1)
# Local witness dsp/string.h only declares memset; proper standard prototypes.
s=s.replace('#include <string.h>','#include <string.h>\nvoid *memcpy(void *,const void *,size_t);\nint memcmp(const void *,const void *,size_t);')
# Expose check function only to independent host CRC test.
s+='\n#ifdef R34_CRC_TEST\nuint32_t r34_checksum(const void*p,size_t n){r34_crc_init();return sum(p,n);}\n#endif\n'
(p/'dsp'/'guard.c').write_text(s);(p/'dsp'/'guard.h').write_bytes((src/'guard.h').read_bytes())
(p/'dsp'/'stress.c').write_text('#define R34_FAULT '+str(fault)+'\n'+('#define R34_BORROW 1\n' if mode=='slice4-borrow' else '')+('#define R34_BUDGET 1\n' if budget else '')+(src/'native-adapter.c').read_text())
f=p/'app.c';s=f.read_text();needle='if(!r32_join())r08_badfx++;'
assert s.count(needle)==1
# This is a DRY fixture, NOT wet capture. Mark entire diagnostic take invalid and stop on guard refuse.
s=s.replace(needle,'if(!r32_join()){r08_badfx++;za_store(&storage.recorder.failed,1);r32_end_draws=r09_draws;r32_finished=1;za_store(&running,0);}')
if budget:
 needle='void r32_start(void);';assert s.count(needle)==1
 s=s.replace(needle,needle+'\nvoid r34_begin(uint32_t);')
 needle='r32_submit(capture_pcm,n);';assert s.count(needle)==1
 s=s.replace(needle,'r34_begin(whole_start);'+needle)
f.write_text(s)

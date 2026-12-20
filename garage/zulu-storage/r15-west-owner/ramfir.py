"""Use documented SDK PLAT_FAR and RAM code guard; no SDK mod or allowance."""
from pathlib import Path
import sys
p=Path(sys.argv[1])/'east'; s=(p/'cadence_fast.c').read_text()
s=s.replace('#include "cadence_fast.h"','#include "cadence_fast.h"\n#include "plat.h"')
a='unsigned r14_fast_required(const r14_fast_src *s,unsigned n){'
b='static inline __attribute__((always_inline)) unsigned r15_required(const r14_fast_src *s,unsigned n){'
assert s.count(a)==1;s=s.replace(a,b)
a='int r14_fast_process(r14_fast_src *s,const int16_t *in,unsigned ni,int32_t *out,unsigned no){\n unsigned required=r14_fast_required(s,no),i=0;'
b='unsigned r14_fast_required(const r14_fast_src *s,unsigned n){return r15_required(s,n);}\nPLAT_RAM_CODE int r14_fast_process(r14_fast_src *s,const int16_t *in,unsigned ni,int32_t *out,unsigned no){\n unsigned required=r15_required(s,no),i=0;'
assert s.count(a)==1;s=s.replace(a,b);(p/'cadence_fast.c').write_text(s)
f=p/'bridge.c';s=f.read_text();a='#define process r14_fast_process';assert s.count(a)==1;s=s.replace(a,'#define process PLAT_FAR(r14_fast_process)');f.write_text(s)

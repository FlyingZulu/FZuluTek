"""Hoist Dekker factors of fixed lane/note coefficients only (same operations).
No control quantization, no fused multiply-add, no approximation. Generated copies only.
"""
from pathlib import Path
import sys
src,dst=map(Path,sys.argv[1:3])
s=src.read_text()
a='static inline __attribute__((always_inline)) pair r37_step(lane*v,unsigned note,unsigned m,control p){'
assert s.count(a)==1
s=s.replace(a,'''typedef struct { pair p; float hi,lo; } r38_split;
typedef struct { r38_split decay,free,driven,excitation,pole; } r38_coeff;
static inline r38_split r38_factor(pair x){
 float c=4097.f*x.hi,hi=c-(c-x.hi);
 return (r38_split){x,hi,x.hi-hi};
}
static inline r38_coeff r38_coeffs(unsigned note,unsigned m){
 return (r38_coeff){r38_factor(modal_decay[m]),r38_factor(feedback[note][m]),
  r38_factor(damped_feedback[note][m]),r38_factor(input_drive[note][m]),
  r38_factor((pair){0.990025f,0x1.14e3bce000000p-26f})};
}
static inline __attribute__((always_inline)) pair r38_right(pair a,r38_split b){
 float ac=4097.f*a.hi,ah=ac-(ac-a.hi),al=a.hi-ah,hi=a.hi*b.p.hi;
 float lo=((ah*b.hi-hi)+ah*b.lo+al*b.hi)+al*b.lo;
 return normalize(hi,lo+(a.lo*b.p.hi+a.hi*b.p.lo));
}
static inline __attribute__((always_inline)) pair r38_left(r38_split a,pair b){
 float bc=4097.f*b.hi,bh=bc-(bc-b.hi),bl=b.hi-bh,hi=a.p.hi*b.hi;
 float lo=((a.hi*bh-hi)+a.hi*bl+a.lo*bh)+a.lo*bl;
 return normalize(hi,lo+(a.p.lo*b.hi+a.p.hi*b.lo));
}
static inline __attribute__((always_inline)) pair r37_step(lane*v,unsigned m,control p,const r38_coeff*k){''')
for a,b in [
 ('times(minus(v->amplitude,scalar(floor)),modal_decay[m])','r38_right(minus(v->amplitude,scalar(floor)),k->decay)'),
 ('const pair pole_squared={0.990025f,0x1.14e3bce000000p-26f};',''),
 ('times(damped_feedback[note][m],v->current)','r38_left(k->driven,v->current)'),
 ('times(scalar(p.input),input_drive[note][m])','r38_right(scalar(p.input),k->excitation)'),
 ('times(pole_squared,v->previous)','r38_left(k->pole,v->previous)'),
 ('times(feedback[note][m],v->current)','r38_left(k->free,v->current)')]:
 assert s.count(a)==1,a;s=s.replace(a,b)
import re
s,n=re.subn(r'(lane v=j->l\[m-\d\];)for',r'\1const r38_coeff k=r38_coeffs(j->m.note,m);for',s)
assert n>=1
s,n=re.subn(r'(lane v=working\[(m|mode)\];)for',lambda x:x[1]+'const r38_coeff k=r38_coeffs(note,'+x[2]+');for',s)
assert n>=1
s,n=re.subn(r'r37_step\(&v,(?:j->m.note|note),(m|mode),([^;]+?)\)',r'r37_step(&v,\1,\2,&k)',s)
assert n>=2
dst.write_text(s)

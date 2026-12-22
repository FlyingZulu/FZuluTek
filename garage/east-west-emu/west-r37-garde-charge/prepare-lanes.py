"""Reorder independent recurrences; preserve each lane's time order and the sum's mode order.
No foreign implementation imported. Two variants: lane traversal and lane traversal+inline."""
from pathlib import Path
import sys
src,dst=map(Path,sys.argv[1:3]);mode=sys.argv[3];assert mode in ('lanes','inline')
s=src.read_text()
a='for(unsigned i=0;i<j->m.n;i++)for(unsigned m=3;m<6;m++)j->term[i][m-3]=r37_step(&j->l[m-3],j->m.note,m,j->c[i]);'
b='for(unsigned m=3;m<6;m++){lane v=j->l[m-3];for(unsigned i=0;i<j->m.n;i++)j->term[i][m-3]=r37_step(&v,j->m.note,m,j->c[i]);j->l[m-3]=v;}'
assert s.count(a)==1;s=s.replace(a,b)
a='for(unsigned i=0;i<n;i++){pair a=subtotal[i];for(unsigned m=3;m<6;m++)a=plus(a,r37_step(&working[m],note,m,controls[offset+i]));pending[offset+i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}'
b='for(unsigned m=3;m<6;m++){lane v=working[m];for(unsigned i=0;i<n;i++)subtotal[i]=plus(subtotal[i],r37_step(&v,note,m,controls[offset+i]));working[m]=v;}\n for(unsigned i=0;i<n;i++)pending[offset+i]=times(subtotal[i],(pair){1.04f,0x1.47ae148p-25f}).hi;'
assert s.count(a)==1;s=s.replace(a,b)
a='for(unsigned i=0;i<n;i++){pair a=scalar(0.f);for(unsigned mode=0;mode<3;mode++)a=plus(a,r37_step(&working[mode],note,mode,controls[off+i]));subtotal[i]=a;}'
b='for(unsigned i=0;i<n;i++)subtotal[i]=scalar(0.f);\n  for(unsigned mode=0;mode<3;mode++){lane v=working[mode];for(unsigned i=0;i<n;i++)subtotal[i]=plus(subtotal[i],r37_step(&v,note,mode,controls[off+i]));working[mode]=v;}'
assert s.count(a)==1;s=s.replace(a,b)
if mode=='inline':
 assert s.count('static pair r37_step(')==1;s=s.replace('static pair r37_step(','static inline __attribute__((always_inline)) pair r37_step(')
dst.write_text(s)

"""Experimental compensated first-difference form on top of stable R39.
Changes generated source and generated header only."""
import pathlib,sys
s=pathlib.Path(sys.argv[1]).read_text()
a='v[13]=loss; v[14]=v[8]*v[8];'
b='v[13]=loss; v[14]=loss*(2-loss);'
assert s.count(a)==1;s=s.replace(a,b)
a='pr d=x*v[13]+v[9+j]*m->states[j]+v[14]*m->prev[j];pr z=m->states[j]+d;m->prev[j]=d;m->states[j]=z;'
b='''pr increment=x*v[13]+v[9+j]*m->states[j]-v[14]*m->prev[j];
   pr corrected=increment-m->comp_d[j],d=m->prev[j]+corrected;
   m->comp_d[j]=(d-m->prev[j])-corrected;
   pr displ=d-m->comp_z[j],z=m->states[j]+displ;
   m->comp_z[j]=(z-m->states[j])-displ;
   m->prev[j]=d;m->states[j]=z;'''
assert s.count(a)==1;s=s.replace(a,b)
pathlib.Path(sys.argv[2]).write_text(s)
h=pathlib.Path(sys.argv[3]).read_text()
a='pr states[4],prev[4];'
assert h.count(a)==1;h=h.replace(a,a+'\n pr comp_d[4],comp_z[4];')
pathlib.Path(sys.argv[4]).write_text(h)

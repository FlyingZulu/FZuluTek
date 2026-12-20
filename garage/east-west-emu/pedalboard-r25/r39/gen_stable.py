"""Generate independent candidate from R34 float. Only the two resonator banks change.
Use position + first difference form of second-order recurrence. Keep all other kernels untouched."""
import sys,pathlib
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='for(unsigned j=0;j<4;j++)v[9+j]=2*cosf(TAU*mn(.44f,(t==PB_MULTI?130*powf(12,a)*powf(1.65f,j):100*powf(4,1-a)*ratios[p->mode][j])/r))*v[8];'
b='''for(unsigned j=0;j<4;j++){
     pr w=TAU*mn(.44f,(t==PB_MULTI?130*powf(12,a)*powf(1.65f,j):100*powf(4,1-a)*ratios[p->mode][j])/r);
     v[9+j]=2*cosf(w)*v[8];
     if(t==PB_MULTI||t==PB_MATIERE){
       pr loss=-expm1f(-1/(r*(.018f+.42f*b))),sh=sinf(w*.5f);
       v[9+j]=-(loss*loss+4*v[8]*sh*sh);
       v[13]=loss; v[14]=v[8]*v[8];
     }
   }'''
assert s.count(a)==1;s=s.replace(a,b)
a='pr sum=0,prod=1,rad=v[8];for(unsigned j=0;j<4;j++){pr z=x*(1-rad)+v[9+j]*m->states[j]-rad*rad*m->prev[j];m->prev[j]=m->states[j];m->states[j]=z;pr y=tanhf(z*8);sum+=y;prod*=y;}'
b='pr sum=0,prod=1;for(unsigned j=0;j<4;j++){pr d=x*v[13]+v[9+j]*m->states[j]+v[14]*m->prev[j];pr z=m->states[j]+d;m->prev[j]=d;m->states[j]=z;pr y=tanhf(z*8);sum+=y;prod*=y;}'
assert s.count(a)==1;s=s.replace(a,b)
pathlib.Path(sys.argv[2]).write_text(s)

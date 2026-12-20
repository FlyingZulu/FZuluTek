"""Hoist only constant/pattern Pulse coefficients, preserving float expression/order.
Mode1 still computes per sample to preserve envelope tracking."""
import pathlib,sys
s=pathlib.Path(sys.argv[1]).read_text()
a='for(unsigned ch=0;ch<2;ch++){\n     mono_state*m=&s->s.mono[ch];'
b='''if(t==PB_PULSE&&p->mode!=1){
     static const pr pattern[4]={0,.7f,.2f,1};
     for(unsigned j=0;j<4;j++){pr motion=p->mode==2?pattern[j]:0;v[j]=mn(.75f,TAU*80*powf(65,mn(1,a+c*motion))/r);}
   }
   for(unsigned ch=0;ch<2;ch++){
     mono_state*m=&s->s.mono[ch];'''
assert s.count(a)==1;s=s.replace(a,b)
a='case PB_PULSE:{static const pr pattern[4]={0,.7f,.2f,1};pr motion=mode==1?m->env:mode==2?pattern[(uint32_t)floorf(time/.24f)%4]:0;pr f=mn(.75f,TAU*80*powf(65,mn(1,a+c*motion))/r);'
b='case PB_PULSE:{pr f=mode==1?mn(.75f,TAU*80*powf(65,mn(1,a+c*m->env))/r):v[mode==2?(uint32_t)floorf(time/.24f)%4:0];'
assert s.count(a)==1;s=s.replace(a,b)
pathlib.Path(sys.argv[2]).write_text(s)

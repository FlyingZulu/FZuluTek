/* R34 Garage, translated from pinned R33 JS host-source. MOJO curve derived
 * from Airwindows / Chris Johnson, MIT; retain source license in R33 archive.
 * No promotion or change to validated donors. */
#include "pb24.h"
#include <math.h>
#include <string.h>
#define PI ((pr)3.1415926535897932384626433832795)
#define TAU (2*PI)
static pr mn(pr a,pr b){return a<b?a:b;}
static pr mx(pr a,pr b){return a>b?a:b;}
static pr ab(pr a){return a<0?-a:a;}
static pr clip(pr a,pr hi){return mx(-hi,mn(hi,a));}
static pr norm(pr a){return mx(0,mn(1,a/100));}
static pr coefficient(pr hz,unsigned sr){return -expm1(-TAU*hz/sr);}
static uint32_t rnd(pr x){return (uint32_t)floor(x+.5);}
static pr jsround(pr x){return floor(x+.5);}
static unsigned has4(unsigned t){return t<=PB_FUZZ||(t>=PB_CHORUS&&t<=PB_PAN)||t==PB_TEMPO||t==PB_PING||t==PB_GATE||t==PB_MATIERE||t==PB_MULTI||t==PB_FEED||t==PB_CRUSH||t==PB_DECI;}
static pr delay_read(const pb_line*l,pr samples){
 pr pos=l->at-mx(1,mn(l->len-2,samples));int32_t q=(int32_t)floor(pos);
 pr frac=pos-q;uint32_t a=q<0?(uint32_t)(q+(int32_t)l->len):(uint32_t)q,next=a+1==l->len?0:a+1;
 return (pr)l->data[a]+frac*((pr)l->data[next]-l->data[a]);
}
static pr fixed_read(const pb_line*l,uint32_t d){return delay_read(l,d);}
static void wr(pb_line*l,pr x){l->data[l->at++]=(float)x;if(l->at==l->len)l->at=0;}
static pr allpass(pb_line*l,pr in,pr g){pr old=fixed_read(l,l->len-2),out=old-g*in;wr(l,in+g*out);return out;}
static uint32_t add(pb24*s,pr len){unsigned k=s->line_count++;s->lines[k].len=(uint32_t)ceil(len)+2;return k;}
static uint32_t addraw(pb24*s,uint32_t len){unsigned k=s->line_count++;s->lines[k].len=len;return k;}
static int configure(pb24*s,const pb_config*p){
 if(!p||p->type>=PB_COUNT||p->rate<8000||p->rate>96000||p->count<3||p->count>4||p->mode>2||p->shimmer>2||!isfinite(p->bpm)||p->head>2||p->fbhead>2||p->drive>100||p->shape>100)return 0;
 for(unsigned i=0;i<p->count;i++)if(!isfinite(p->value[i])||p->value[i]<0||p->value[i]>100)return 0;
 memset(s,0,sizeof *s);s->p=*p;unsigned t=p->type,r=p->rate;
 pr a=s->a=norm(p->value[0]),b=s->b=norm(p->value[1]),c=s->c=norm(p->value[2]),d=s->d=p->count==4?norm(p->value[3]):c;
 pr k=s->k4=has4(t)&&p->count==4?d:-1;
 s->mix=has4(t)?c:d;
 pr *v=s->coef;
 if(t<=PB_MOJO){
   if(t==PB_MOJO&&p->count!=4)return 0;
   pr gain=t==PB_MOJO?d:t==PB_RAT?b:c,lev=t==PB_FUZZ?a:t==PB_RAT||t==PB_MOJO?c:b,tone=t==PB_FUZZ?b:a;
   v[0]=1+gain*gain*(t==PB_OD?12:t==PB_RAT?60:t==PB_FUZZ?120:13*gain);
   v[1]=t==PB_OD?.12:t==PB_FUZZ?.25:0;
   v[2]=(t==PB_RAT||t==PB_FUZZ)?clip(v[1],1):v[1]/sqrt(1+v[1]*v[1]);
   v[3]=coefficient(t==PB_MOJO?10000:700*pow(17,tone),r);
   v[4]=coefficient(260,r);v[5]=exp(-TAU*5/r);
   v[6]=pow(2,11-8*a);v[7]=1+rnd(11*b);v[8]=1.2*lev*lev;
   s->s.drive[0].prev=s->s.drive[1].prev=v[1];
 }else if(t<=PB_PAN){
   pr rate=t==PB_FLANGER?b:t==PB_PAN?c:a;
   v[0]=.05*pow(2,7*rate)*TAU/r;
   v[1]=t==PB_FLANGER?a:t==PB_PAN?b:c;
   s->mix=t==PB_FLANGER?c:t==PB_PAN?a:b;
   v[2]=k<0?0:rnd(k*5);
   if(t<=PB_FLANGER){add(s,r*.032);add(s,r*.032);} /* unused LFO delay arrays of TREM/PAN omitted */
 }else if(t<=PB_PING){
   static const pr divs[]={.125,1./6,.25,1./3,.375,.5,2./3,.75,1,1.5,2,3,4};
   pr seconds=t==PB_BBD?(p->long_bbd?.08*pow(30,a):mn(.551,.002*pow(320,a))):t==PB_PING?.055*pow(18,a):(60/mx(30,mn(300,p->bpm)))*divs[rnd(a*12)];
   v[0]=r*seconds;add(s,v[0]);if(t!=PB_BBD)add(s,v[0]);
   v[1]=coefficient(t==PB_BBD?800*pow(16,c):t==PB_TEMPO&&k>=0&&k!=.5?6600*pow(4,2*k-1):6600,r);
   v[2]=coefficient(t==PB_BBD?115:28,r);
   pr regen=mx(0,(b-.82)/.18);v[3]=t==PB_BBD?.95*b+.33*regen*regen:.92*b;
 }else if(t<=PB_SHIM){
   int wide=t==PB_BLACK,spring=t==PB_PLATE&&p->spring,shim=t==PB_SHIM,gated=t==PB_GATE;
   static const pr delays[3][4]={{.0297,.0371,.0419,.0533},{.0913,.1139,.1377,.1597},{.0197,.0269,.0361,.0497}};
   const pr* ds=delays[wide?1:spring?2:0];
   pr rt=wide?.85+14*a*a:.24+4.9*a*a;
   for(unsigned j=0;j<4;j++){add(s,rnd(ds[j]*r));v[j]=pow(10,-3*ds[j]/rt);}
   v[4]=coefficient(700*pow(16,gated||shim?.5:1-b),r);
   v[5]=(!gated&&!shim)?rnd(c*.19*r):0;
   add(s,v[5]);add(s,v[5]);add(s,mx(1,rnd(r*(spring?.0017:.0063))));add(s,mx(1,rnd(r*(spring?.0029:.0091))));
   if(spring)add(s,mx(1,rnd(r*.0037)));
   if(shim){v[6]=rnd(r*.046);add(s,v[6]+3);}
   v[7]=exp(-1/(r*(.065+a*.13)*(gated&&k>=0&&k!=.5?pow(4,2*k-1):1)));
   v[8]=coefficient(33,r);v[9]=.008*pow(48,b);
   if(shim){s->mix=c;v[10]=p->shimmer==1?261.625565*pow(2,rnd(d*11)/12.):0;if(v[10])for(unsigned j=0;j<3;j++){pr w=TAU*v[10]*(1u<<j)/r,alpha=sin(w)/18,den=1+alpha;pr *q=s->s.rev.coeff[j];q[0]=alpha/den;q[1]=-q[0];q[2]=-2*cos(w)/den;q[3]=(1-alpha)/den;}}
 }else{
   static const pr ratios[3][4]={{1,1.59,2.14,2.91},{1,2.76,5.4,8.93},{1,1.42,2.37,3.88}};
   v[0]=t==PB_CRUSH?10*pow((pr)r/10,b):300*pow((pr)r/300,a);
   v[1]=pow(2,1+14*a);v[2]=r*(.09+.37*a);v[3]=exp(-1/(.06*r));
   v[4]=k<0||k==0?1:coefficient(16000*pow(32,-k),r);
   v[5]=55*pow(24,a);v[6]=k<0||k==.5?.65:mn(.99,.65*pow(4,2*k-1));
   v[7]=pow(2,2*k-1);v[8]=exp(-1/(r*(.018+.42*b)));
   for(unsigned j=0;j<4;j++)v[9+j]=2*cos(TAU*mn(.44,(t==PB_MULTI?130*pow(12,a)*pow(1.65,j):100*pow(4,1-a)*ratios[p->mode][j])/r))*v[8];
   for(unsigned ch=0;ch<2;ch++){
     mono_state*m=&s->s.mono[ch];m->phase=1;m->clock=1;m->seed=0x9328765u;
     if(t==PB_TAPE||t==PB_RETOUR||t==PB_FEED||t==PB_ESPACE){
       /* Fixed settings only: circular memory needs oldest reachable tap +1,
          not unused two-second history. Retain the donor 2*r cap. */
       pr maxread=t==PB_TAPE?3*v[2]*(1+c*(.004+.0006)):
         t==PB_RETOUR?(p->mode?jsround(v[2]):2*jsround(v[2])-1):
         t==PB_FEED?r/v[5]:r*c*.15;
       uint32_t cap=(uint32_t)mn(2*r,mx(2,ceil(maxread)+1));
       addraw(s,cap);
       if(t==PB_ESPACE){static const pr tm[4]={.031,.037,.041,.053};for(unsigned j=0;j<4;j++)addraw(s,rnd(tm[j]*r*(1+.18*p->mode)));}
     }
   }
 }
 return 1;
}
size_t pb24_bytes(const pb_config*p){pb24 s;if(!configure(&s,p))return (size_t)-1;size_t n=0;for(unsigned i=0;i<s.line_count;i++)n+=(size_t)s.lines[i].len*sizeof(float);return n;}
int pb24_init(pb24*s,const pb_config*p,void*pool,size_t bytes){
 if(!s)return 0;
 pb24 z;if(!configure(&z,p))return 0;size_t need=0;for(unsigned i=0;i<z.line_count;i++)need+=(size_t)z.lines[i].len*sizeof(float);
 if(bytes<need||(need&&(!pool||(uintptr_t)pool%_Alignof(float))))return 0;
 float*q=pool;for(unsigned j=0;j<z.line_count;j++){z.lines[j].data=q;q+=z.lines[j].len;}if(need)memset(pool,0,need);*s=z;return 1;
}
static pr integral(pr x,int hard){return hard?(ab(x)<=1?.5*x*x:ab(x)-.5):sqrt(1+x*x);}
static pr drive(pb24*s,drive_state*m,pr in){
 unsigned t=s->p.type;pr*v=s->coef,w;
 if(t==PB_MOJO){
  if(!m->counter){
   pr x=v[0]*in,mag=ab(x),safe=mag>.65?(x<0?-1:1)*(.65+.22*tanh((mag-.65)/.22)):x;
   pr curve=sqrt(sqrt(ab(safe)));pr shaped=curve>1e-8?.987654321*sin(safe*curve*PI/2)/curve:safe*1.55169;
   m->held=jsround(shaped*v[6])/v[6];
  }
  if(++m->counter==(unsigned)v[7])m->counter=0;
  w=m->held;
 }else{
  int hard=t==PB_RAT||t==PB_FUZZ;m->bass+=v[4]*(in-m->bass);
  pr x=v[0]*(t==PB_RAT?in-.65*m->bass:in)+v[1],delta=x-m->prev,mid=(x+m->prev)*.5;
  w=(ab(delta)<.0001?(hard?clip(mid,1):mid/sqrt(1+mid*mid)):(integral(x,hard)-integral(m->prev,hard))/delta)-v[2];
  m->prev=x;
 }
 m->dc=w-m->old+v[5]*m->dc;m->old=w;m->lp1+=v[3]*(m->dc-m->lp1);m->lp2+=v[3]*(m->lp1-m->lp2);return m->lp2*v[8];
}
static pr shaped(pb24*s){pr p=s->phase,u=p/TAU;switch((unsigned)s->coef[2]){
 case 0:return sin(p);case 1:return 1-4*ab(u-.5);case 2:return u<.5?1:-1;case 3:return 2*u-1;case 4:return 1-2*u;default:{uint32_t h=(s->cycle+1)*0x45d9f3bu;h=(h^(h>>16))*0x45d9f3bu;return ((pr)h/4294967295.0)*2-1;}}}
static void mod(pb24*s,pr l,pr r,pr*wl,pr*wr0){
 unsigned t=s->p.type,sr=s->p.rate;pr depth=s->coef[1],wave=t>=PB_TREM?shaped(s):sin(s->phase);
 s->phase+=s->coef[0];if(s->phase>=TAU){s->phase-=TAU;s->cycle++;}
 if(t==PB_TREM){pr amp=1-depth*(.5+.5*wave);*wl=l*amp;*wr0=r*amp;}
 else if(t==PB_PAN){*wl=l*sqrt(1-depth*wave);*wr0=r*sqrt(1+depth*wave);}
 else{int f=t==PB_FLANGER;pr center=f?.0024:.014,span=(f?.002:.008)*depth;
  pr dl=delay_read(&s->lines[0],sr*(center+span*wave)),dr=delay_read(&s->lines[1],sr*(center+span*(s->k4<0||s->k4==.5?cos(s->phase):sin(s->phase+PI*s->k4))));
  pr fb=f?.63:.08;wr(&s->lines[0],l+dl*fb);wr(&s->lines[1],r+dr*fb);
  *wl=f?.55*(l+dl):.22*l+.78*dl;*wr0=f?.55*(r+dr):.22*r+.78*dr;}
}
static void delay_step(pb24*s,pr l,pr r,pr*wl,pr*wr0){
 unsigned t=s->p.type;pr*v=s->coef,*lp=s->s.echo.lp,*bass=s->s.echo.bass;pb_line*left=&s->lines[0],*right=&s->lines[t==PB_BBD?0:1];
 pr a=delay_read(left,v[0]),b=delay_read(right,v[0]);lp[0]+=v[1]*(a-lp[0]);lp[1]+=v[1]*(b-lp[1]);bass[0]+=v[2]*(lp[0]-bass[0]);bass[1]+=v[2]*(lp[1]-bass[1]);pr w=lp[0]-bass[0],z=lp[1]-bass[1];
 if(t==PB_BBD)wr(left,tanh(.5*(l+r)*(s->p.mic?2.8:1)+v[3]*w));
 else if(t==PB_PING){wr(left,.5*(l+r)+v[3]*z);wr(right,.5*(l-r)+v[3]*w);}
 else{wr(left,l+v[3]*w);wr(right,r+v[3]*z);}
 if(t==PB_PING&&s->k4>=0&&s->k4!=1){pr mid=(w+z)*.5,side=(w-z)*.5*s->k4;*wl=mid+side;*wr0=mid-side;}
 else{*wl=w;*wr0=z;}
}
static pr reson(pb24*s,unsigned j,pr x){
 pr *co=s->s.rev.coeff[j];pr b0=co[0],b2=co[1],a1=co[2],a2=co[3];
 reson_state*q=&s->s.rev.reson[j];pr y=b0*x+b2*q->x2-a1*q->y1-a2*q->y2;q->x2=q->x1;q->x1=x;q->y2=q->y1;q->y1=y;return y;
}
static void reverb(pb24*s,pr l,pr r,pr*wl,pr*wr0,pr ratio){
 unsigned t=s->p.type;int spring=t==PB_PLATE&&s->p.spring,shim=t==PB_SHIM,gated=t==PB_GATE;pr*v=s->coef;
 pr inL=v[5]?fixed_read(&s->lines[4],(uint32_t)v[5]):l,inR=v[5]?fixed_read(&s->lines[5],(uint32_t)v[5]):r;
 if(v[5]){wr(&s->lines[4],l);wr(&s->lines[5],r);}
 pr dl=allpass(&s->lines[6],inL,spring?.78:.61),dr=allpass(&s->lines[7],inR,spring?-.74:.59),spread=spring?allpass(&s->lines[8],(dl+dr)*.5,-.69):0;
 pr taps[4],avg=0;
 for(unsigned j=0;j<4;j++){taps[j]=fixed_read(&s->lines[j],s->lines[j].len-2);s->s.rev.damping[j]+=v[4]*(taps[j]-s->s.rev.damping[j]);avg+=.5*s->s.rev.damping[j];}
 pr common=.36*(dl+dr)+.4*spread,side=.24*(dl-dr);
 for(unsigned j=0;j<4;j++)wr(&s->lines[j],(j%2?common-side:common+side)+v[j]*(avg-s->s.rev.damping[j])*(shim?.77:1)+s->s.rev.shifted);
 pr w=.37*(taps[0]+taps[2]-.65*taps[1]),z=.37*(taps[1]+taps[3]-.65*taps[2]);
 if(shim){
  pr phase=s->s.rev.phase,other=phase+.5;if(other>=1)other-=1;pr weight=.5-.5*cos(TAU*phase);
  pr lift=weight*delay_read(&s->lines[8],2+v[6]*(1-phase))+(1-weight)*delay_read(&s->lines[8],2+v[6]*(1-other));
  wr(&s->lines[8],.5*(w+z));phase+=(ratio-1)/v[6];if(phase>=1)phase-=1;s->s.rev.phase=phase;
  pr enriched=v[10]? .72*lift+.28*(reson(s,0,lift)+reson(s,1,lift)+reson(s,2,lift)):lift;
  s->s.rev.shifted=clip(enriched,1)*.15*s->b;
 }else s->s.rev.shifted=0;
 if(gated){s->s.rev.env=mx(mx(ab(l),ab(r)),s->s.rev.env*v[7]);s->s.rev.gate+=v[8]*((s->s.rev.env>v[9]?1:0)-s->s.rev.gate);w*=s->s.rev.gate;z*=s->s.rev.gate;}
 *wl=w;*wr0=z;
}
static pr rng(mono_state*m){m->seed=m->seed*1664525u+1013904223u;return (pr)m->seed/4294967296.0;}
static pr ringread(const pb_line*l,pr n){uint32_t delay=(uint32_t)mn(l->len-1,mx(1,jsround(n)));return l->data[l->at>=delay?l->at-delay:l->at+l->len-delay];}
static pr fallback(pb24*s,unsigned ch,pr x){
 unsigned t=s->p.type,r=s->p.rate,mode=s->p.mode;mono_state*m=&s->s.mono[ch];pr a=s->a,b=s->b,c=s->c,k=s->k4,*v=s->coef;
 pr time=(pr)s->pos/r;pb_line*ring=&s->lines[ch*(t==PB_ESPACE?5:1)];pr wet=m->wet;m->env=mx(ab(x),m->env*v[3]);
 switch(t){
 case PB_DECI:case PB_CRUSH:
  m->smooth+=mn(1,v[0]/r*(.5+2*b))*(x-m->smooth);
  if(m->phase>=1){m->phase-=1;if(t==PB_DECI){m->held=mode?x:m->smooth;if(k>=0&&k!=0)m->clock=1+k*.45*(2*rng(m)-1);}
  else{pr original=tanh(x*(1.2+s->p.drive/25.))*v[1];pr dither=0;if(k>=0&&k!=0&&x!=0){pr u=rng(m),z=rng(m);dither=k*(u-z);}m->held=jsround(original+dither)/v[1];}}
  m->phase+=t==PB_DECI&&k>=0&&k!=0?mn(1,v[0]/r*m->clock):v[0]/r;
  wet=m->held;if(t==PB_CRUSH&&mode)wet+=(x-wet)*mn(.8,m->env*1.6);break;
 case PB_TAPE:{pr wobble=1+c*(.004*sin(TAU*.7*time)+.0006*sin(TAU*6*time));pr h[3];for(unsigned j=0;j<3;j++)h[j]=ringread(ring,(j+1)*v[2]*wobble);
  wet=(h[s->p.head]+h[2])*.5;m->smooth+=(.85-.75*c)*(h[s->p.fbhead]-m->smooth);ring->data[ring->at]=(float)tanh(x+m->smooth*b*.94);break;}
 case PB_RETOUR:{uint32_t n=(uint32_t)mx(2,jsround(v[2])),q=(uint32_t)(s->pos%n);wet=ringread(ring,mode?n:2*q+1);wet*=mn(1,mn((pr)q/96,(pr)(n-q)/96));m->smooth+=(.08+.87*c)*(wet-m->smooth);wet=m->smooth;ring->data[ring->at]=(float)(x+wet*b*.8);break;}
 case PB_FEED:wet=ringread(ring,r/(v[5]*(1+(mode?m->env:0))));m->smooth+=v[6]*(wet-m->smooth);ring->data[ring->at]=(float)tanh(x+b*.98*m->smooth);break;
 case PB_MATIERE:case PB_MULTI:{pr sum=0,prod=1,rad=v[8];for(unsigned j=0;j<4;j++){pr z=x*(1-rad)+v[9+j]*m->states[j]-rad*rad*m->prev[j];m->prev[j]=m->states[j];m->states[j]=z;pr y=tanh(z*8);sum+=y;prod*=y;}
  wet=t==PB_MULTI&&mode?tanh(prod*75):sum*.4;
  if(t==PB_MATIERE&&k>=0&&k!=0){m->dampstate+=v[4]*(wet-m->dampstate);wet=m->dampstate;}if(t==PB_MULTI&&k>=0&&k!=.5)wet*=v[7];break;}
 case PB_ESPACE:{ring->data[ring->at]=(float)x;pr taps[4],sum=0;for(unsigned j=0;j<4;j++){pb_line*l=ring+1+j;taps[j]=l->data[l->at];sum+=taps[j];}
  pr pre=ringread(ring,r*c*.15);for(unsigned j=0;j<4;j++){m->states[j]+=(.95-.85*b)*(sum*.5-taps[j]-m->states[j]);wr(ring+1+j,pre+m->states[j]*(.45+.52*a));}wet=sum*.3;if(mode==2){m->smooth+=.0009*(wet-m->smooth);wet=.45*wet+m->smooth;}break;}
 case PB_PULSE:{static const pr pattern[4]={0,.7,.2,1};pr motion=mode==1?m->env:mode==2?pattern[(uint32_t)floor(time/.24)%4]:0;pr f=mn(.75,TAU*80*pow(65,mn(1,a+c*motion))/r);m->lp+=f*m->bp;pr hp=x-m->lp-(1.8-1.55*b)*m->bp;m->bp+=f*hp;pr shape=s->p.shape/50.;wet=shape<1?m->lp*(1-shape)+m->bp*shape:m->bp*(2-shape)+hp*(shape-1);break;}
 }
 if(t==PB_TAPE||t==PB_RETOUR||t==PB_FEED||t==PB_ESPACE){if(++ring->at==ring->len)ring->at=0;}
 m->wet=wet;m->dc+=.001*(wet-m->dc);return x*(1-s->mix)+(wet-m->dc)*s->mix;
}
int pb24_process(pb24*s,const float*l,const float*r,float*outl,float*outr,const pr*ratios,size_t n){
 if(!s||(!ratios&&s->p.type==PB_SHIM&&s->p.shimmer==2))return 0;
 unsigned t=s->p.type;
 for(size_t i=0;i<n;i++){
  pr x=l[i],y=r[i],a=0,b=0;
  if(t<=PB_MOJO){a=drive(s,&s->s.drive[0],x);b=drive(s,&s->s.drive[1],y);if(s->k4>=0&&s->k4!=1){a=x+s->k4*(a-x);b=y+s->k4*(b-y);}}
  else if(t<=PB_PAN){mod(s,x,y,&a,&b);a=x+s->mix*(a-x);b=y+s->mix*(b-y);}
  else if(t<=PB_PING){delay_step(s,x,y,&a,&b);a=x+s->mix*(a-x);b=y+s->mix*(b-y);}
  else if(t<=PB_SHIM){pr ratio=ratios?ratios[i]:2;reverb(s,x,y,&a,&b,ratio);a=x+s->mix*(a-x);b=y+s->mix*(b-y);}
  else{a=fallback(s,0,x);b=fallback(s,1,y);}
  outl[i]=(float)a;outr[i]=(float)b;s->pos++;
 }
 return 1;
}

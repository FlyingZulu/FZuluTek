#include "tools.h"
#ifndef ZULU_FM1_UNITY
#include <string.h>
#endif
#include "fastmath.h"
#define PI 3.14159265358979323846f
static float zt_lim(float x,float a,float b){return !(x>=a)?a:x>b?b:x;}
static float zt_sane(float x){return x==x?zt_lim(x,-1,1):0;}
static float zt_glide(float a,float b,float dt,float sec){return sec<=0?b:a+(b-a)*zt_lim(dt/sec,0,1);}
/* Upstream fm_exp2_nf shifts a negative signed exponent (UBSan). Use only nonnegative exponents, reciprocal for negative. */
static float zt_exp2(float x){if(x < -126.f)return 0;return x<0?1.f/fm_exp2f(-x):fm_exp2f(x);}
static float zt_pow(float x,float y){return x<=0?0:zt_exp2(y*fm_log2f(x));}
static float zt_shape(float x,float p){return x<=0?0:zt_pow(x,p);}
const z_desc z_tools[Z_NTOOLS]={
 {"KEY TRACK",{"ROOT","SLOPE","CURVE","LAG"},{0,-1,.5f,0},{127,1,2,1000},{60,1,1,0},1},
 {"SPECTRAL CARVER",{"FREQ","SPREAD","WIDTH","DEPTH"},{80,.25f,.1f,0},{8000,2,1,24},{1000,1,.35f,0},0},
 {"DYNAMIC CONTOUR",{"SENS","CURVE","ATTACK","RELEASE"},{-1,.5f,0,0},{1,2,2000,5000},{1,1,10,150},0},
 {"MOD MIX",{"IN 1","IN 2","IN 3","IN 4"},{-1,-1,-1,-1},{1,1,1,1},{0,0,0,0},0},
 {"HARMONICS",{"PARTIALS","TILT","ODD/EVEN","SPREAD"},{1,0,-1,0},{16,3,1,.01f},{4,1,0,0},1},
 {"UNCERTAINTY",{"RATE","RANGE","MEMORY","GLIDE"},{.05f,0,0,0},{20,1,.99f,1},{1,.5f,.35f,.3f},0},
 {"PULSER",{"RATE","COUNT","CURVE","WIDTH"},{.5f,1,-1,.05f},{40,16,1,.95f},{8,4,0,.25f},2},
 {"FUNCTION",{"RISE","FALL","SHAPE","MODE"},{1,1,.5f,0},{10000,10000,2,2},{100,300,1,0},8}
};
int z_allowed(unsigned west,unsigned type){return type<Z_NTOOLS&&(west?type>=Z_HARM:type<Z_HARM);}
static void zt_eq_coeff(z_tool*t){float f=t->p[0],spread=t->p[1],width=t->p[2],depth=t->p[3];
 for(int i=0;i<3;i++){float hz=zt_lim(f*zt_exp2((i-1)*spread),20,.45f*t->fs),w=2*PI*hz/t->fs,c=fm_cosf(w),s=fm_sinf(w),A=zt_exp2(-depth/12.0411998f),q=1/(zt_exp2(width*.5f)-zt_exp2(-width*.5f)),alpha=s/(2*q),a0=1+alpha/A;z_biquad*b=&t->u.carve.target[i];b->b0=(1+alpha*A)/a0;b->b1=-2*c/a0;b->b2=(1-alpha*A)/a0;b->a1=b->b1;b->a2=(1-alpha/A)/a0;}}
int z_init(z_tool*t,unsigned type,float fs,uint32_t seed){if(!t||type>=Z_NTOOLS||!(fs>=8000&&fs<=192000))return 0;memset(t,0,sizeof *t);t->type=(uint8_t)type;t->running=1;t->fs=fs;memcpy(t->p,z_tools[type].def,sizeof t->p);if(type==Z_UNCERT){t->u.uncertain.rng=seed?seed:1;t->u.uncertain.interval=1;}if(type==Z_CARVE){zt_eq_coeff(t);memcpy(t->u.carve.b,t->u.carve.target,sizeof t->u.carve.b); }return 1;}
int z_set(z_tool*t,unsigned k,float v){if(!t||t->type>=Z_NTOOLS||k>=4||!(v>=-1e20f&&v<=1e20f))return 0;const z_desc*d=&z_tools[t->type];v=zt_lim(v,d->lo[k],d->hi[k]);if(d->discrete&(1u<<k))v=fm_floorf(v+.5f);if(v==t->p[k])return 1;t->p[k]=v;if(t->type==Z_CARVE)zt_eq_coeff(t);return 1;}
void z_note(z_tool*t,unsigned note,unsigned vel){if(!t||note>127||vel>127)return;unsigned j=0;while(j<t->nnotes&&t->notes[j]!=note)j++;if(j<t->nnotes){for(unsigned k=j+1;k<t->nnotes;k++)t->notes[k-1]=t->notes[k];t->nnotes--;}if(vel){t->notes[t->nnotes++]=(uint8_t)note;t->vel[note]=(uint8_t)vel;}}
void z_start(z_tool*t){if(t)t->running=1;}
void z_stop(z_tool*t){if(!t)return;t->running=0;t->nnotes=0;t->flags=0;t->out=0;if(t->type==Z_PULSE)memset(&t->u.pulse,0,sizeof t->u.pulse);if(t->type==Z_FUNC)memset(&t->u.func,0,sizeof t->u.func);if(t->type==Z_HARM)t->u.harm.level=0;if(t->type==Z_UNCERT){t->u.uncertain.target=0;t->u.uncertain.start=0;t->u.uncertain.phase=0;t->u.uncertain.seen=0;}}
static float zt_randunit(uint32_t *r){uint32_t x=*r;x^=x<<13;x^=x>>17;x^=x<<5;*r=x;return (float)(x>>8)*(2.0f/16777215.0f)-1;}
static float zt_pulse_interval(z_tool*t){float i=t->u.pulse.count>1?(float)t->u.pulse.index/(t->u.pulse.count-1):0;return zt_exp2(-2*t->p[2]*i)/t->p[0];}
static void zt_pulse_start(z_tool*t){float interval=zt_pulse_interval(t);t->u.pulse.remain+=interval;t->u.pulse.high=interval*t->p[3];t->u.pulse.index++;t->flags|=Z_TRIG;}
float z_control(z_tool*t,float dt,const float in[4],int trig,int gate,int extclock){if(!t||!(dt>0&&dt<=.02f)||!t->running)return 0;t->flags=0;float *p=t->p,goal=0;
 switch(t->type){
 case Z_TRACK:if(t->nnotes){float x=zt_lim(((float)t->notes[t->nnotes-1]-p[0])/48,-1,1);goal=p[1]*(x<0?-1:1)*zt_shape(fm_fabsf(x),p[2]);}t->out=zt_glide(t->out,goal,dt,p[3]*.001f);break;
 case Z_CONTOUR:if(t->nnotes)goal=p[0]*zt_shape(t->vel[t->notes[t->nnotes-1]]/127.f,p[1]);t->out=zt_glide(t->out,goal,dt,(fm_fabsf(goal)>fm_fabsf(t->out)?p[2]:p[3])*.001f);break;
 case Z_MIX:for(int i=0;i<4;i++)goal+=p[i]*(in?zt_sane(in[i]):0);t->out=zt_lim(goal,-1,1);break;
 case Z_UNCERT:{float interval=1/p[0];t->u.uncertain.phase+=dt;t->u.uncertain.clock_age+=dt;int fire=extclock?trig:t->u.uncertain.phase>=interval;if(fire){if(extclock&&t->u.uncertain.seen)t->u.uncertain.interval=zt_lim(t->u.uncertain.clock_age,dt,20);else if(!extclock)t->u.uncertain.interval=interval;t->u.uncertain.seen=1;t->u.uncertain.clock_age=0;t->u.uncertain.start=t->out;t->u.uncertain.target=p[2]*t->u.uncertain.target+(1-p[2])*zt_randunit(&t->u.uncertain.rng);t->u.uncertain.phase=0;}float f=p[3]>0?zt_lim(t->u.uncertain.phase/(t->u.uncertain.interval*p[3]),0,1):1;t->out=p[1]==0?0:zt_lim(t->u.uncertain.start+(p[1]*t->u.uncertain.target-t->u.uncertain.start)*f,-p[1],p[1]);break;}
 case Z_PULSE:if(trig){t->u.pulse.count=(uint8_t)p[1];t->u.pulse.index=0;t->u.pulse.remain=0;zt_pulse_start(t);}else if(t->u.pulse.count){t->u.pulse.remain-=dt;t->u.pulse.high-=dt;if(t->u.pulse.index<t->u.pulse.count&&t->u.pulse.remain<=0)zt_pulse_start(t);else if(t->u.pulse.index==t->u.pulse.count&&t->u.pulse.high<=0){t->u.pulse.count=0;t->flags=Z_EOB;}}t->out=t->u.pulse.count&&t->u.pulse.high>0?1:0;break;
 case Z_FUNC:{unsigned mode=(unsigned)p[3];if(trig||(mode==2&&!t->u.func.stage)||(mode==1&&gate&&!t->u.func.stage)){t->u.func.phase=zt_shape(t->out,1/p[2]);t->u.func.stage=1;}if(mode==1&&!gate&&t->u.func.stage==1)t->u.func.stage=3;if(t->u.func.stage==1){t->u.func.phase+=dt/(p[0]*.001f);if(t->u.func.phase>=.999999f){t->u.func.phase=1;t->flags|=Z_EOR;t->u.func.stage=(mode==1&&gate)?2:3;}}else if(t->u.func.stage==2){if(!gate)t->u.func.stage=3;}else if(t->u.func.stage==3){t->u.func.phase-=dt/(p[1]*.001f);if(t->u.func.phase<=.000001f){t->u.func.phase=0;t->flags|=Z_EOC;t->u.func.stage=0;}}t->out=zt_shape(zt_lim(t->u.func.phase,0,1),p[2]);break;}
 default:break;}return t->out;}
/* update oscillator coefficients once per control block (not per sample). */
void z_harm_prepare(z_tool*t,float hz){if(!t||t->type!=Z_HARM)return;float sum=0;hz=zt_lim(hz,0,t->fs*.45f);for(int i=0;i<16;i++){float k=(float)(i+1),f=hz*k*fm_sqrtf((1+t->p[3]*k*k)/(1+t->p[3]));float w=(i==0)?1:((i+1)%2?1-fm_maxf(t->p[2],0):1+fm_minf(t->p[2],0));float a=(i<(int)t->p[0]&&f<t->fs*.45f)?w*zt_pow(k,-t->p[1]):0;t->u.harm.target[i]=a;t->u.harm.inc[i]=f<t->fs*.45f?f/t->fs:0;if(f>=t->fs*.45f)t->u.harm.gain[i]=0;sum+=a;}for(int i=0;i<16;i++)t->u.harm.target[i]/=fm_maxf(sum,1);}
float z_audio(z_tool*t,float in,float hz,int gate){(void)hz;if(!t)return 0;if(!t->running)return t->type==Z_CARVE?in:0;if(t->type==Z_CARVE){if(!(in>=-1&&in<=1))in=0;float y=in;for(int i=0;i<3;i++){z_biquad*b=&t->u.carve.b[i],*to=&t->u.carve.target[i];float c=zt_lim(1/(t->fs*.005f),0,1);b->b0+=(to->b0-b->b0)*c;b->b1+=(to->b1-b->b1)*c;b->b2+=(to->b2-b->b2)*c;b->a1+=(to->a1-b->a1)*c;b->a2+=(to->a2-b->a2)*c;float v=b->b0*y+b->z1;b->z1=fm_flush(b->b1*y-b->a1*v+b->z2);b->z2=fm_flush(b->b2*y-b->a2*v);y=v;}t->u.carve.wet=zt_glide(t->u.carve.wet,t->p[3]>0?1:0,1/t->fs,.005f);return t->u.carve.wet<.00001f&&t->p[3]==0?in:in+(y-in)*t->u.carve.wet;}
 if(t->type==Z_HARM){float y=0;for(int i=0;i<16;i++){float*g=&t->u.harm.gain[i],*ph=&t->u.harm.phase[i];*g=zt_glide(*g,t->u.harm.target[i],1/t->fs,.003f);if(*g<.00001f)continue;*ph+=t->u.harm.inc[i];if(*ph>=1)*ph-=1;y+=*g*fm_sinf(*ph*2*PI);}t->u.harm.level=zt_glide(t->u.harm.level,gate?1:0,1/t->fs,.005f);return y*t->u.harm.level;}return in;}

#ifndef ZULU_SIGNATURE_TOOLS_H
#define ZULU_SIGNATURE_TOOLS_H
#include <stdint.h>
enum { Z_TRACK, Z_CARVE, Z_CONTOUR, Z_MIX, Z_HARM, Z_UNCERT, Z_PULSE, Z_FUNC, Z_NTOOLS };
enum { Z_TRIG=1, Z_EOR=2, Z_EOC=4, Z_EOB=8 };
typedef struct { const char *name; const char *label[4]; float lo[4],hi[4],def[4]; uint8_t discrete; } z_desc;
extern const z_desc z_tools[Z_NTOOLS];
typedef struct { float b0,b1,b2,a1,a2,z1,z2; } z_biquad;
typedef struct {
 float p[4],out,fs; uint8_t type,flags,running,nnotes,notes[128],vel[128];
 union {
 struct { z_biquad b[3], target[3]; float wet; } carve;
 struct { float phase[16],gain[16],target[16],inc[16],level; } harm;
 struct { uint32_t rng; float target,start,phase,interval,clock_age; uint8_t seen; } uncertain;
 struct { float remain,high; uint8_t count,index; } pulse;
 struct { float phase; uint8_t stage; } func;
 } u;
} z_tool;
int z_allowed(unsigned west,unsigned type);
int z_init(z_tool *t,unsigned type,float fs,uint32_t seed);
int z_set(z_tool *t,unsigned k,float val);
void z_note(z_tool *t,unsigned note,unsigned vel);
void z_start(z_tool *t);
void z_stop(z_tool *t);
float z_control(z_tool *t,float dt,const float in[4],int trig,int gate,int extclock);
void z_harm_prepare(z_tool *t,float hz);
float z_audio(z_tool *t,float in,float hz,int gate);
#endif

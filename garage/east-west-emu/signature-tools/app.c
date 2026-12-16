/* Standalone FM-1 diagnostic: only the four local Tools; not the production instrument. */
#define ZULU_FM1_UNITY 1
#include "tools.c"
#define BENCH_FIRST (ZULU_WEST?Z_HARM:Z_TRACK)
static z_tool bank[4];
static volatile int selected, enabled;
static volatile uint32_t key_request, trigger_request;
static volatile float param_request[4][4];
static volatile float meter;
static int active=-1, last_key=-1;
static uint32_t audio_keys, ui_btn, consumed_trigger;
static float osc, amp, ctrl_time;
void app_init(void){for(int i=0;i<4;i++){z_init(&bank[i],BENCH_FIRST+i,44100,123u+i);for(int k=0;k<4;k++)param_request[i][k]=bank[i].p[k];}selected=0;enabled=0;}
void app_panic(void){enabled=0;key_request=0;}
void app_say(const char*a,const char*b){(void)a;(void)b;}
void app_ui_init(void){lcd_fill(0,0,240,240,C_BLACK);}
static void sync_keys(z_tool*t,uint32_t mask){uint32_t diff=audio_keys^mask;for(int k=0;k<NKEYS;k++)if(diff&(1u<<k)){z_note(t,53u+(unsigned)k,(mask&(1u<<k))?100:0);if(mask&(1u<<k))last_key=k;}audio_keys=mask;if(t->nnotes)last_key=(int)t->notes[t->nnotes-1]-53;else last_key=-1;}
void app_render(int32_t*lr,uint32_t n,uint32_t master){int idx=selected,on=enabled;z_tool*t=&bank[idx];uint32_t keys=on?key_request:0;int trig=0;if(active!=idx){if(active>=0)z_stop(&bank[active]);active=idx;audio_keys=0;z_start(t);osc=amp=ctrl_time=0;}if(on&&!t->running)z_start(t);if(!on&&t->running)z_stop(t);if(on){trig=(keys&~audio_keys)!=0||trigger_request!=consumed_trigger;sync_keys(t,keys);}else{audio_keys=0;last_key=-1;}consumed_trigger=trigger_request;for(int k=0;k<4;k++)z_set(t,k,param_request[idx][k]);float hz=last_key>=0?440*zt_exp2((53+last_key-69)/12.f):220;uint32_t packet;int port;while(plat_midi_in(&packet,&port)){} /* diagnostic input: panel only */
 if(t->type==Z_HARM)z_harm_prepare(t,hz);
 for(uint32_t i=0;i<n;i++){float y=0;ctrl_time+=1.f/44100.f;if(ctrl_time>=.001f){float inputs[4]={fm_sinf(osc*2*PI),.2f,-.5f,.5f};z_control(t,ctrl_time,inputs,trig,keys!=0,0);trig=0;ctrl_time=0;}
 if(on){osc+=hz/44100.f;if(osc>=1)osc-=1;float wave=fm_sinf(osc*2*PI);if(t->type==Z_CARVE){float x=.15f*wave+.15f*fm_sinf(osc*4*PI)+.15f*fm_sinf(osc*8*PI);y=z_audio(t,x,hz,1);}else if(t->type==Z_HARM)y=z_audio(t,0,hz,keys!=0);else {float a=t->type==Z_TRACK||t->type==Z_MIX||t->type==Z_UNCERT?.5f+.5f*t->out:t->out;y=wave*a;}}
 amp+=( (on?.15f:0)-amp)*.005f;float s=zt_lim(y*amp*(float)master/4096.f,-.8f,.8f);lr[2*i]=lr[2*i+1]=(int32_t)(s*8388607.f);}meter=on?t->out:0;}
static void num(char*b,int n){char tmp[12];unsigned a=(unsigned)(n<0?-n:n);int i=0;if(n<0)*b++='-';do{tmp[i++]=(char)('0'+a%10);a/=10;}while(a);while(i)*b++=tmp[--i];*b=0;}
void app_input_only(void){uint32_t b=plat_buttons(),k=plat_keys(),newb=b&~ui_btn;int d=plat_enc(EN_SELECT);if(d)selected=(int)zt_lim((float)(selected+d),0,3);if(newb&(1u<<B_PLAY)){enabled=!enabled;trigger_request++;}if(newb&(1u<<B_HOME))enabled=0;key_request=k;ui_btn=b;const z_desc*t=&z_tools[BENCH_FIRST+selected];for(int j=0;j<4;j++){d=plat_enc(EN_K1+j);if(!d)continue;float step=(t->hi[j]-t->lo[j])/100;int discrete=(t->discrete>>j)&1;float v=param_request[selected][j];if(discrete)step=1;param_request[selected][j]=zt_lim(v+d*step,t->lo[j],t->hi[j]);}plat_leds(b,k);}
void app_frame(void){app_input_only();char buf[20];const z_desc*t=&z_tools[BENCH_FIRST+selected];cv_begin(240,48,C_BLACK);cv_text(8,5,&FONT_B,APP_NAME,C_WHITE);cv_text(8,25,&FONT_S,t->name,C_HI);cv_blit(0,0);cv_begin(240,84,C_BLACK);cv_text(8,6,&FONT_S,enabled?"RUNNING":"STOPPED",C_WHITE);cv_text(8,28,&FONT_XS,"CPU % / XRUNS",C_GRAY);num(buf,(int)plat_cpu_pct());cv_text(125,28,&FONT_XS,buf,C_WHITE);num(buf,(int)plat_xruns());cv_text(180,28,&FONT_XS,buf,C_WHITE);int x=(int)(120+100*zt_lim(meter,-1,1));cv_rect(20,54,200,4,C_GRAY);cv_rect(x,49,3,14,C_HI);cv_blit(0,48);cv_begin(240,108,C_BLACK);for(int k=0;k<4;k++){int x0=k*60;float v=param_request[selected][k];cv_text(x0+3,4,&FONT_XS,t->label[k],C_WHITE);cv_rect(x0+4,26,52,5,C_GRAY);cv_rect(x0+4,26,(int)(52*(v-t->lo[k])/(t->hi[k]-t->lo[k])),5,C_HI);num(buf,(int)(v*100));cv_text(x0+3,38,&FONT_XS,buf,C_WHITE);}cv_text(5,70,&FONT_XS,"VALUES x100 / SELECT / PLAY",C_GRAY);cv_text(5,89,&FONT_XS,"HOME STOP - DIAGNOSTIC ONLY",C_GRAY);cv_blit(0,132);}
#ifdef PLAT_HOST
int app_expect(const char*s,int*got){if(!strcmp(s,"page"))*got=selected;else if(!strcmp(s,"run"))*got=enabled;else if(!strcmp(s,"type"))*got=BENCH_FIRST+selected;else if(!strcmp(s,"k1"))*got=(int)(param_request[selected][0]*100);else return 0;return 1;}
#endif

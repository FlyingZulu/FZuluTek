/* Garage witness only. Not an EAST/WEST runtime or an approved UI.
 * Main loop owns all media and lifecycle; CPU0 render is the sole consumer.
 * Explicit arm, async discovery, explicit start, sticky loss, explicit stop. */
#include <stdint.h>

#include "boost_safe.h"
#include "boost_worker.h"
enum { W_NORMAL, W_ARMED, W_READY, W_ACTIVE, W_LOST, W_ERROR };
static zb_storage storage __attribute__((aligned(4))) PLAT_POOL;
static zs_voice voice[4];
static zs_worker arbiter;
static za_word running,blocks,empty_blocks,wrong,push_fail,panic_req;
static unsigned stage, prev_btn, takes, published, rejects, last_msg;
static unsigned tracks=4;
static uint32_t arm_ms;
static uint8_t render_pcm[4][512], capture_pcm[1024];
static char partial[]="CAP0.PART", final[]="CAP0.WAV";
static const char *names[]={"S0.WAV","S1.WAV","S2.WAV","S3.WAV"};
static int32_t signed_pcm(const uint8_t *p){unsigned v=p[0]|((unsigned)p[1]<<8);return v>=32768?(int32_t)v-65536:(int32_t)v;}
static void to_pcm(uint8_t *p,int32_t x){uint16_t v=(uint16_t)x;p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static int32_t fixture_word(unsigned t,unsigned f){return (int32_t)((t+1)*1000u)+(int32_t)(f%256u)-128;}
void app_init(void){zb_init(&storage);za_init(&running,0);za_init(&blocks,0);za_init(&empty_blocks,0);za_init(&wrong,0);za_init(&push_fail,0);za_init(&panic_req,0);stage=W_NORMAL;}
static void loss(void){zs_worker_media_lost(&storage,voice);stage=W_LOST;}
static void stop(void){
    /* On CPU0 main loop cannot run concurrently with its render ISR.
       Atomic flag is published before any handles can be invalidated. */
    za_store(&running,0);
    if(storage.recorder.opened&&zb_record_finish(&storage.recorder,storage.staging)==ZB_OK)published++;
    for(unsigned t=0;t<tracks;t++)if(storage.reader[t].opened)(void)zb_reader_close(&storage.reader[t]);
    plat_sd_stop();plat_drive_select(PLAT_DRIVE_MCARD);stage=W_NORMAL;
}
static void start(void){
    if(stage!=W_READY){rejects++;return;}
    partial[3]=final[3]=(char)('0'+takes%10);takes++;
    for(unsigned t=0;t<tracks;t++){
        if(zb_reader_open(&storage.reader[t],names[t],44100,1)!=ZB_OK||
           zs_init(&voice[t],&storage.reader[t])!=ZB_OK){stage=W_ERROR;stop();return;}
        for(unsigned j=0;j<4;j++)if(zb_reader_fill(&storage.reader[t],storage.staging)!=ZB_OK){stage=W_ERROR;stop();return;}
    }
    if(zb_record_open(&storage.recorder,partial,final,44100,2)!=ZB_OK){stage=W_ERROR;stop();return;}
    arbiter.next=0;za_store(&blocks,0);za_store(&empty_blocks,0);za_store(&wrong,0);za_store(&push_fail,0);
    stage=W_ACTIVE;za_store(&running,1);
}
static void input(void){
    unsigned b=plat_buttons(),down=b&~prev_btn;prev_btn=b;
    if((down&(1u<<B_ENV))&&stage==W_NORMAL)tracks=tracks==4?1:tracks==1?2:4;
    if(down&(1u<<B_SEL)){
        if(stage==W_NORMAL){plat_drive_select(PLAT_DRIVE_USB);stage=W_ARMED;arm_ms=plat_ms();}
        else if(stage==W_ACTIVE||stage==W_LOST){rejects++;}
        else stop();
    }
    if(down&(1u<<B_PLAY))start();
    if(down&(1u<<B_REC))stop();
}
void app_loop(void){
    int msg=plat_usb_host_msg();
    if(msg!=USBH_MSG_NONE)last_msg=(unsigned)msg;
    if(za_load(&panic_req)){za_store(&panic_req,0);stop();return;}
    if(stage==W_ARMED){
        if(plat_drive_usb())stage=plat_sd_start()==0?W_READY:W_ERROR;
        else if(plat_ms()-arm_ms>=5000u)stage=W_ERROR;
    }else if(stage==W_ACTIVE||stage==W_READY){
        if(msg==USBH_MSG_LOST||!plat_drive_usb()||plat_sd_state()!=1)loss();
        else if(stage==W_ACTIVE&&zs_worker_tick(&arbiter,&storage,voice)==ZB_IO)loss();
    }
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
    unsigned i,t;memset(lr,0,n*2*sizeof(*lr));
    if(!za_load(&running)||n>APP_BLOCK)return;
    unsigned b=za_load(&blocks),bad=0,empty=0;
    for(t=0;t<tracks;t++){
        int rc=zs_render(&voice[t],render_pcm[t],n);
        if(rc!=ZB_OK)empty=1;
    }
    for(i=0;i<n;i++){
        int32_t s=0;
        for(t=0;t<tracks;t++){
            int32_t x=signed_pcm(render_pcm[t]+2*i);
            if(!empty&&x!=fixture_word(t,b*APP_BLOCK+i))bad++;
            s+=x;
        }
        /* Witness-only mono sum, below clipping on the supplied test tones. */
        to_pcm(capture_pcm+4*i,s);to_pcm(capture_pcm+4*i+2,s);
        lr[2*i]=lr[2*i+1]=s*(int32_t)master_q12/16;
    }
    if(!za_load(&storage.recorder.failed)&&zb_record_push(&storage.recorder,capture_pcm,n)!=ZB_OK)
        za_store(&push_fail,za_load(&push_fail)+1);
    za_store(&blocks,b+1);
    if(empty){za_store(&empty_blocks,za_load(&empty_blocks)+1);za_store(&storage.recorder.failed,1);}
    if(bad)za_store(&wrong,za_load(&wrong)+bad);
}
void app_panic(void){za_store(&running,0);za_store(&panic_req,1);}
void app_ui_init(void){lcd_fill(0,0,240,240,C_BLACK);}
void app_frame(void){input();}
void app_input_only(void){input();}
void app_say(const char *a,const char *b){(void)a;(void)b;}
static int witness_eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
int app_expect(const char *what,int *got){
    if(witness_eq(what,"w_stage"))*got=(int)stage;
    else if(witness_eq(what,"w_blocks"))*got=(int)za_load(&blocks);
    else if(witness_eq(what,"w_empty"))*got=(int)za_load(&empty_blocks);
    else if(witness_eq(what,"w_wrong"))*got=(int)za_load(&wrong);
    else if(witness_eq(what,"w_push_fail"))*got=(int)za_load(&push_fail);
    else if(witness_eq(what,"w_published"))*got=(int)published;
    else if(witness_eq(what,"w_rejects"))*got=(int)rejects;
    else if(witness_eq(what,"w_size"))*got=(int)sizeof(storage);
    else if(witness_eq(what,"w_tracks"))*got=(int)tracks;
    else if(witness_eq(what,"w_msg"))*got=(int)last_msg;
    else return 0;
    return 1;
}

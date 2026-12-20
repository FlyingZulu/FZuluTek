/* Original Zulu test harness; includes the unchanged upstream model.
   Not a physical USB test. */
#define main upstream_main
#ifndef UPSTREAM_MODEL
#define UPSTREAM_MODEL "upstream/tests/usbdisk_test.c"
#endif
#include UPSTREAM_MODEL
#undef main
#include "boost.h"
#include "boost_mode.h"
#include <time.h>
#include <assert.h>

#define T(c) do{if(!(c)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#c);exit(1);}}while(0)
static zb_storage z;
static unsigned tests, frames_verified;
static uint16_t sample(unsigned track,uint32_t frame,unsigned channel){
    return (uint16_t)(track*413u+frame*7919u+channel*173u);
}
static void little(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static uint16_t from(const uint8_t *p){return (uint16_t)(p[0]|(unsigned)p[1]<<8);}
static void fixture(const char *name,unsigned track,uint32_t rate,unsigned ch,uint32_t frames) {
    FIL f; UINT got; uint8_t h[44]={0}, b[1024];
    memcpy(h,"RIFF",4);memcpy(h+8,"WAVEfmt ",8);memcpy(h+36,"data",4);
    uint32_t v[]={36+frames*ch*2,16,rate,rate*ch*2,frames*ch*2};
    unsigned offsets[]={4,16,24,28,40};
    for(unsigned i=0;i<5;i++)for(unsigned k=0;k<4;k++)h[offsets[i]+k]=(uint8_t)(v[i]>>(k*8));
    little(h+20,1);little(h+22,ch);little(h+32,ch*2);little(h+34,16);
    T(f_open(&f,name,FA_CREATE_NEW|FA_WRITE)==FR_OK);
    T(f_write(&f,h,44,&got)==FR_OK&&got==44);
    for(uint32_t f0=0;f0<frames;){
        uint32_t n=frames-f0;if(n>256)n=256;
        for(uint32_t i=0;i<n;i++)for(unsigned c=0;c<ch;c++)little(b+2*(i*ch+c),sample(track,f0+i,c));
        T(f_write(&f,b,n*ch*2,&got)==FR_OK&&got==n*ch*2);f0+=n;
    }
    T(f_close(&f)==FR_OK);
}
static unsigned block_count=0;
static uint64_t callback_ns=0, callback_max_ns=0;
static uint64_t now_ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static void exercise(unsigned rate,unsigned ch,unsigned tracks,unsigned capture,unsigned id,unsigned longcase) {
    char p[4][20], part[20], final[20]; uint32_t len[4]={8191,12001,16403,19013};
    uint8_t data[4][1024], master[1024], out[1024]; uint32_t frames=256*240;
    FILINFO st; FIL f; UINT got;
    if(longcase){frames=rate*60u;for(unsigned i=0;i<4;i++)len[i]=frames-1001u-i*97u;}
    T(frames%256==0);
    zb_init(&z);
    for(unsigned i=0;i<tracks;i++){
        snprintf(p[i],sizeof p[i],"S%02u_%u.WAV",id,i);
        fixture(p[i],i,rate,ch,len[i]);
        T(zb_reader_open(&z.reader[i],p[i],rate,ch)==ZB_OK);
        for(unsigned j=0;j<4;j++)T(zb_reader_fill(&z.reader[i],z.staging)==ZB_OK);
    }
    snprintf(part,sizeof part,"R%02u.PART",id);snprintf(final,sizeof final,"R%02u.WAV",id);
    if(capture)T(zb_record_open(&z.recorder,part,final,rate,2)==ZB_OK);
    for(uint32_t f0=0;f0<frames;f0+=256) {
        uint32_t commands=um.cmds;uint64_t a=now_ns();
        for(unsigned t=0;t<tracks;t++)T(zb_reader_render(&z.reader[t],data[t],256)==ZB_OK);
        if(capture){
            /* Synthetic test mix, not EAST/WEST: unsigned modulo sum of the fixture words. */
            for(unsigned i=0;i<256;i++)for(unsigned c=0;c<2;c++){
                uint32_t sum=0;for(unsigned t=0;t<tracks;t++)sum+=from(data[t]+2*(i*ch+(ch==1?0:c)));
                little(master+2*(i*2+c),(uint16_t)sum);
            }
            T(zb_record_push(&z.recorder,master,256)==ZB_OK);
        }
        uint64_t duration=now_ns()-a;callback_ns+=duration;if(duration>callback_max_ns)callback_max_ns=duration;block_count++;
        T(commands==um.cmds); /* no SCSI transport operation in render/push */
        for(unsigned t=0;t<tracks;t++)for(unsigned i=0;i<256;i++)for(unsigned c=0;c<ch;c++)
            T(from(data[t]+2*(i*ch+c))==sample(t,(f0+i)%len[t],c));
        for(unsigned t=0;t<tracks;t++){
            if(ZB_RING-zb_available(&z.reader[t].ring)>=ZB_PAGE)T(zb_reader_fill(&z.reader[t],z.staging)==ZB_OK);
        }
        if(capture&&zb_available(&z.recorder.ring)>=ZB_PAGE)T(zb_record_drain(&z.recorder,z.staging)==ZB_OK);
    }
    if(capture){
        T(zb_record_finish(&z.recorder,z.staging)==ZB_OK);
        T(f_stat(part,&st)==FR_NO_FILE);
        T(f_open(&f,final,FA_READ)==FR_OK&&f_size(&f)==44+frames*4);
        T(f_read(&f,out,44,&got)==FR_OK&&got==44&&memcmp(out,"RIFF",4)==0);
        for(uint32_t f0=0;f0<frames;f0+=256){
            T(f_read(&f,out,1024,&got)==FR_OK&&got==1024);
            for(unsigned i=0;i<256;i++)for(unsigned c=0;c<2;c++){
                uint32_t sum=0;for(unsigned t=0;t<tracks;t++)sum+=sample(t,(f0+i)%len[t],ch==1?0:c);
                T(from(out+2*(i*2+c))==(uint16_t)sum);
            }
        }
        T(f_close(&f)==FR_OK); T(zb_record_open(&z.recorder,part,final,rate,2)==ZB_IO);
        T(f_unlink(final)==FR_OK);
    }
    for(unsigned i=0;i<tracks;i++) {
        T(zb_reader_close(&z.reader[i])==ZB_OK);
        /* Reread master entire payload after capture, no modification. */
        T(f_open(&f,p[i],FA_READ)==FR_OK&&f_lseek(&f,44)==FR_OK);
        for(uint32_t j=0;j<len[i];){
            uint32_t n=len[i]-j;if(n>256)n=256;
            T(f_read(&f,out,n*ch*2,&got)==FR_OK&&got==n*ch*2);
            for(uint32_t k=0;k<n;k++)for(unsigned c=0;c<ch;c++)T(from(out+2*(k*ch+c))==sample(i,j+k,c));
            j+=n;
        }
        T(f_close(&f)==FR_OK&&f_unlink(p[i])==FR_OK);
    }
    frames_verified+=frames*tracks;
    printf("PASS %uHz %u ch %u streams capture=%u %u frames each\n",rate,ch,tracks,capture,frames); tests++;
}
int main(void){
    static uint8_t work[FF_MAX_SS], b[1024];
    FILINFO st;
    T(upstream_main()==0);
    /* Upstream leaves USB mounted but damaged sectors were intentional; use a new blank fixture drive. */
    plat_sd_stop();memset(um.img,0,UM_BLOCKS*512u);um_plug();
    T(plat_sd_start()==SD_E_NOFS);
    #ifdef ZB_FAT32
    MKFS_PARM opts={.fmt=FM_FAT32|FM_SFD,.n_fat=1,.align=1,.au_size=512};
    T(f_mkfs("",&opts,work,sizeof work)==FR_OK&&plat_sd_start()==0);
    T(sd_fs.fs_type==FS_FAT32);
#else
    T(f_mkfs("",0,work,sizeof work)==FR_OK&&plat_sd_start()==0);
#endif
    printf("MODEL medium sectors=%u FatFs type=%u\n",UM_BLOCKS,sd_fs.fs_type);
    unsigned id=0;
    for(unsigned rate=44100;rate<=48000;rate+=3900)
      for(unsigned ch=1;ch<=2;ch++)for(unsigned t=1;t<=4;t*=2)
        for(unsigned capture=0;capture<=1;capture++)exercise(rate,ch,t,capture,++id,0);
#ifdef ZB_FAT32
    exercise(48000,1,4,1,++id,1); /* 60 seconds; actual 4-file PCM I/O + stereo recording */
#endif
    /* Missing or wrong format, empty reader and ring wrap at uint32 rollover. */
    zb_init(&z);fixture("TEST.WAV",2,48000,1,277);
    T(zb_reader_open(&z.reader[0],"TEST.WAV",44100,1)==ZB_INVALID);
    T(zb_reader_open(&z.reader[0],"TEST.WAV",48000,2)==ZB_INVALID);
    T(zb_reader_open(&z.reader[0],"MISSING.WAV",48000,1)==ZB_IO);
    T(zb_reader_open(&z.reader[0],"TEST.WAV",48000,1)==ZB_OK);
    memset(b,0x55,sizeof b);T(zb_reader_render(&z.reader[0],b,256)==ZB_EMPTY);
    for(unsigned i=0;i<512;i++)T(b[i]==0);
    atomic_store(&z.reader[0].ring.get,UINT32_MAX-511);atomic_store(&z.reader[0].ring.put,UINT32_MAX-511);
    T(zb_reader_fill(&z.reader[0],z.staging)==ZB_OK);
    T(zb_reader_render(&z.reader[0],b,256)==ZB_OK);
    for(unsigned i=0;i<256;i++)T(from(b+2*i)==sample(2,i,0));
    T(zb_reader_close(&z.reader[0])==ZB_OK&&f_unlink("TEST.WAV")==FR_OK);
    puts("PASS missing/format refusal, empty, uint32 wrap");tests++;
    /* Overflow is latched and refuses to publish a final. */
    T(zb_record_open(&z.recorder,"FULL.PART","FULL.WAV",48000,2)==ZB_OK);
    for(unsigned i=0;i<16;i++)T(zb_record_push(&z.recorder,b,256)==ZB_OK);
    T(zb_record_push(&z.recorder,b,256)==ZB_FULL);
    T(zb_record_finish(&z.recorder,z.staging)==ZB_IO);
    T(f_stat("FULL.WAV",&st)==FR_NO_FILE&&f_stat("FULL.PART",&st)==FR_OK);
    T(f_unlink("FULL.PART")==FR_OK);
    puts("PASS queue overflow cannot publish final");tests++;
    /* Simulated medium removal: stale recording fails, remount preserves original. */
    fixture("MASTER.WAV",3,48000,1,8191);
    T(zb_reader_open(&z.reader[0],"MASTER.WAV",48000,1)==ZB_OK);
    T(zb_reader_fill(&z.reader[0],z.staging)==ZB_OK);
    T(zb_record_open(&z.recorder,"LOST.PART","LOST.WAV",48000,2)==ZB_OK);
    T(zb_record_push(&z.recorder,b,256)==ZB_OK&&zb_record_drain(&z.recorder,z.staging)==ZB_OK);
    um.session=0;
    T(zb_reader_fill(&z.reader[0],z.staging)==ZB_IO);
    T(zb_record_push(&z.recorder,b,256)==ZB_OK);
    T(zb_record_drain(&z.recorder,z.staging)==ZB_IO);
    T(zb_record_finish(&z.recorder,z.staging)==ZB_IO);
    (void)zb_reader_close(&z.reader[0]);
    um_plug();T(plat_sd_start()==0);
    T(f_stat("LOST.WAV",&st)==FR_NO_FILE);
    T(f_stat("MASTER.WAV",&st)==FR_OK&&st.fsize==44+8191*2);
    puts("PASS removal/refusal of final; master remains on remount");tests++;
    /* Malformed RIFF declared size beyond actual file. */
    { FIL f; UINT n; uint8_t bad[12]={'R','I','F','F',255,255,255,127,'W','A','V','E'};
      T(f_open(&f,"BAD.WAV",FA_CREATE_NEW|FA_WRITE)==FR_OK);
      T(f_write(&f,bad,sizeof bad,&n)==FR_OK&&n==sizeof bad&&f_close(&f)==FR_OK);
      T(zb_reader_open(&z.reader[0],"BAD.WAV",48000,1)==ZB_INVALID);
      T(f_unlink("BAD.WAV")==FR_OK);
    }
    puts("PASS malformed RIFF rejected");tests++;
    /* Actual FatFs full disk. Extend a filler until no more bytes can be written. */
    { FIL filler; UINT got; uint8_t pad[4096]={0};
      T(zb_record_open(&z.recorder,"SPACE.PART","SPACE.WAV",48000,2)==ZB_OK);
      T(f_open(&filler,"FILL.BIN",FA_CREATE_NEW|FA_WRITE)==FR_OK);
      do { T(f_write(&filler,pad,sizeof pad,&got)==FR_OK); } while(got==sizeof pad);
      T(f_close(&filler)==FR_OK);
      int r=ZB_OK;
      for(unsigned j=0;j<20&&r==ZB_OK;j++){
          T(zb_record_push(&z.recorder,b,256)==ZB_OK);
          r=zb_record_drain(&z.recorder,z.staging);
      }
      T(r==ZB_IO&&zb_record_finish(&z.recorder,z.staging)==ZB_IO);
      T(f_stat("SPACE.WAV",&st)==FR_NO_FILE);
      T(f_unlink("FILL.BIN")==FR_OK);
    }
    puts("PASS full filesystem refuses final");tests++;
    { zbm m; zb_init(&z); plat_sd_stop(); plat_drive_select(PLAT_DRIVE_MCARD);zbm_init(&m);
      T(zbm_enter_usb(&m,0)==ZB_INVALID&&m.state==ZBM_NORMAL&&!host_on);
      T(zbm_enter_usb(&m,1)==ZB_OK&&m.state==ZBM_READY&&host_on);
      T(zbm_enter_usb(&m,1)==ZB_INVALID);
      T(zb_reader_open(&z.reader[0],"MASTER.WAV",48000,1)==ZB_OK);
      T(zbm_leave(&m,&z,1)==ZB_INVALID);
      T(zb_reader_close(&z.reader[0])==ZB_OK);
      T(zbm_leave(&m,&z,0)==ZB_INVALID&&host_on);
      um.session=0;T(zbm_poll(&m)==ZB_IO&&m.state==ZBM_ERROR&&host_on);
      T(zbm_leave(&m,&z,1)==ZB_OK&&m.state==ZBM_NORMAL&&!host_on);
      T(zbm_enter_usb(&m,1)==ZB_IO&&m.state==ZBM_ERROR&&host_on);
      um_plug();T(zbm_poll(&m)==ZB_IO); /* no automatic activation */
      T(zbm_leave(&m,&z,1)==ZB_OK&&!host_on);
      T(zbm_enter_usb(&m,1)==ZB_OK&&m.state==ZBM_READY);
      T(zbm_leave(&m,&z,1)==ZB_OK&&!host_on);
    }
    puts("PASS explicit NORMAL/BOOST switch, live/handle rejection, loss and manual remount");tests++;
    printf("RESULT scenarios=%u reader_frames_exact=%u callback_blocks=%u mean_callback_ns=%llu max_callback_ns=%llu\n",
      tests,frames_verified,block_count,(unsigned long long)(callback_ns/block_count),(unsigned long long)callback_max_ns);
    printf("RAM sizeof_storage=%zu ring=%zu reader=%zu recorder=%zu FIL=%zu atoms_lockfree=%d\n",
      sizeof z,sizeof(zb_ring),sizeof(zb_reader),sizeof(zb_recorder),sizeof(FIL),atomic_is_lock_free(&z.reader[0].ring.put));
    free(um.img);free(sdm.img);return 0;
}

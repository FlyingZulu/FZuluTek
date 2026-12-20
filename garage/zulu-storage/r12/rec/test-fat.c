/* True SDK FatFs + SD protocol + model, no physical USB. */
#define main sdk_sd_main
#include "sd_test.c"
#undef main
#include "boost.h"
#include <assert.h>
static zb_storage z;
static unsigned char pcm[1024],back[1024],work[4096];
static void create(void){
 card(131072,1,1);
 MKFS_PARM opt={.fmt=FM_FAT32|FM_SFD,.n_fat=1,.align=1,.au_size=512};
 assert(plat_sd_start()==SD_E_NOFS);
 assert(f_mkfs("",&opt,work,sizeof work)==FR_OK&&plat_sd_start()==0);
 zb_init(&z);assert(zb_layout(&z,4,R11_CAPTURE4_BYTES)==ZB_OK);
 for(unsigned i=0;i<sizeof pcm;i++)pcm[i]=(unsigned char)(i*17u+37u);
}
static void open_rec(const char *p,const char*f){assert(zb_record_open(&z.recorder,p,f,44100,2)==ZB_OK);assert(!za_load(&z.recorder.failed));}
static void push(unsigned blocks){for(unsigned j=0;j<blocks;j++)assert(zb_record_push(&z.recorder,pcm,256)==ZB_OK);}
static void absent_final(const char*p){FILINFO st;assert(f_stat(p,&st)==FR_NO_FILE);}
static void check(const char *p,unsigned blocks){
 FIL f;UINT n;assert(f_open(&f,p,FA_READ)==FR_OK);assert(f_size(&f)==512u+blocks*1024u);
 assert(f_read(&f,back,512,&n)==FR_OK&&n==512&&!memcmp(back,"RIFF",4)&&!memcmp(back+504,"data",4));
 unsigned dat=(unsigned)back[508]|(unsigned)back[509]<<8|(unsigned)back[510]<<16|(unsigned)back[511]<<24;
 assert(dat==blocks*1024u);
 for(unsigned j=0;j<blocks;j++){assert(f_read(&f,back,1024,&n)==FR_OK&&n==1024);assert(!memcmp(back,pcm,1024));}
 assert(f_close(&f)==FR_OK);
}
static void good(const char*p,const char*f){open_rec(p,f);push(9);assert(zb_record_finish(&z.recorder,z.staging)==ZB_OK);check(f,9);absent_final(p);}
int main(void){
 create();good("A.PART","A.WAV");
 // overflow sticky, no overwrite or publish, next session must be new name
 open_rec("B.PART","B.WAV");push(z.recorder.ring.cap/1024);
 assert(zb_record_push(&z.recorder,pcm,256)==ZB_FULL&&za_load(&z.recorder.failed));
 assert(zb_record_push(&z.recorder,pcm,256)==ZB_IO);
 assert(zb_record_finish(&z.recorder,z.staging)==ZB_IO);assert(za_load(&z.recorder.failed));absent_final("B.WAV");
 assert(zb_record_open(&z.recorder,"B.PART","B.WAV",44100,2)==ZB_IO);
 good("C.PART","C.WAV");check("A.WAV",9);puts("PASS overflow and sticky failure, distinct take recovers, old WAV exact");
 // final conflict introduced after open must not overwrite
 open_rec("D.PART","D.WAV");push(2);
 FIL f;UINT n;assert(f_open(&f,"D.WAV",FA_CREATE_NEW|FA_WRITE)==FR_OK);assert(f_write(&f,"KEEP",4,&n)==FR_OK&&n==4&&f_close(&f)==FR_OK);
 assert(zb_record_finish(&z.recorder,z.staging)==ZB_IO);assert(za_load(&z.recorder.failed));
 assert(f_open(&f,"D.WAV",FA_READ)==FR_OK&&f_size(&f)==4);assert(f_read(&f,back,4,&n)==FR_OK&&n==4&&!memcmp(back,"KEEP",4)&&f_close(&f)==FR_OK);
 puts("PASS final name collision preserves existing file");
 // media removed while finalizing pending data; simulate physical removal in SD model
 open_rec("E.PART","E.WAV");push(4);assert(zb_record_drain(&z.recorder,z.staging)==ZB_OK);
 push(4);sdm.absent=1;
 assert(zb_record_finish(&z.recorder,z.staging)==ZB_IO);assert(za_load(&z.recorder.failed));
 sdm.absent=0;sdm_power_cycle();assert(plat_sd_start()==0);absent_final("E.WAV");check("A.WAV",9);
 good("F.PART","F.WAV");puts("PASS simulated media loss at finish, no final, remount and new capture");
 // nearly full FAT volume, actual short write, no publication
 DWORD freec;FATFS *fs;assert(f_getfree("",&freec,&fs)==FR_OK&&freec>16);
 assert(f_open(&f,"FILL.BIN",FA_CREATE_NEW|FA_WRITE)==FR_OK);
 assert(f_expand(&f,(FSIZE_t)(freec-8)*fs->csize*512u,1)==FR_OK);assert(f_close(&f)==FR_OK);
 open_rec("G.PART","G.WAV");push(8);assert(zb_record_finish(&z.recorder,z.staging)==ZB_IO);assert(za_load(&z.recorder.failed));absent_final("G.WAV");
 assert(f_unlink("FILL.BIN")==FR_OK);good("H.PART","H.WAV");check("A.WAV",9);
 puts("PASS short write near-full FAT, no final, freed space and new take");
 free(sdm.img);return 0;
}

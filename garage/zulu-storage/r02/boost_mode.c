#include "boost_mode.h"
#include "plat.h"
void zbm_init(zbm *m){m->state=ZBM_NORMAL;m->last_error=0;}
int zbm_enter_usb(zbm *m,int quiescent){
    if(!quiescent||m->state!=ZBM_NORMAL)return ZB_INVALID;
    m->state=ZBM_MOUNTING;
    plat_drive_select(PLAT_DRIVE_USB);
    m->last_error=plat_sd_start();
    m->state=m->last_error?ZBM_ERROR:ZBM_READY;
    return m->last_error?ZB_IO:ZB_OK;
}
int zbm_poll(zbm *m){
    if(m->state==ZBM_READY&&plat_sd_state()!=1){
        m->last_error=plat_sd_state();m->state=ZBM_ERROR;
    }
    return m->state==ZBM_ERROR?ZB_IO:ZB_OK;
}
int zbm_leave(zbm *m,const zb_storage *z,int quiescent){
    if(!quiescent||m->state==ZBM_MOUNTING||z->recorder.opened)return ZB_INVALID;
    for(unsigned i=0;i<ZB_TRACKS;i++)if(z->reader[i].opened)return ZB_INVALID;
    if(m->state==ZBM_NORMAL)return ZB_OK;
    plat_sd_stop();
    plat_drive_select(PLAT_DRIVE_MCARD); /* returns USB port to device; no card mount */
    m->last_error=0;m->state=ZBM_NORMAL;return ZB_OK;
}

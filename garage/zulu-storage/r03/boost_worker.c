#include "boost_worker.h"
#include <limits.h>
unsigned zs_worker_select(const zs_worker *w,const zb_storage *z){
    unsigned best=UINT_MAX;
    uint32_t best_head=0,best_rate=1;
    for(unsigned j=0;j<=ZB_TRACKS;j++){
        unsigned i=(w->next+j)%(ZB_TRACKS+1);
        uint32_t head,rate;
        if(i==ZB_TRACKS){
            const zb_recorder *r=&z->recorder;
            if(!r->opened||atomic_load(&r->failed))continue;
            uint32_t used=zb_available(&r->ring);
            if(used<ZB_PAGE||used>ZB_RING)continue;
            head=ZB_RING-used;rate=r->rate*r->channels*2;
        }else{
            const zb_reader *r=&z->reader[i];
            if(!r->opened||r->io_error)continue;
            head=zb_available(&r->ring);
            if(head>ZB_RING-ZB_PAGE)continue;
            rate=r->rate*r->channels*2;
        }
        /* Smaller estimated seconds-to-empty/full first. Rotating ties. */
        if(rate&&(best==UINT_MAX||(uint64_t)head*best_rate<(uint64_t)best_head*rate)){
            best=i;best_head=head;best_rate=rate;
        }
    }
    return best;
}
int zs_worker_tick(zs_worker *w,zb_storage *z,zs_voice v[ZB_TRACKS]){
    unsigned i=zs_worker_select(w,z);
    if(i==UINT_MAX)return ZB_EMPTY;
    w->next=(i+1)%(ZB_TRACKS+1);
    if(i==ZB_TRACKS)return zb_record_drain(&z->recorder,z->staging);
    int rc=zb_reader_fill(&z->reader[i],z->staging);
    if(rc==ZB_IO)zs_media_fault(&v[i]);
    return rc;
}

void zs_worker_media_lost(zb_storage *z,zs_voice v[ZB_TRACKS]){
    for(unsigned i=0;i<ZB_TRACKS;i++)if(z->reader[i].opened){
        z->reader[i].io_error=1;
        zs_media_fault(&v[i]);
    }
    if(z->recorder.opened)atomic_store(&z->recorder.failed,1);
}

#ifndef R14_QUEUE_H
#define R14_QUEUE_H
#include "boost_atomic.h"
#include <stdint.h>
#ifndef R14_CAP
#define R14_CAP 1024u
#endif
#if (R14_CAP<512u || (R14_CAP & (R14_CAP-1u)))
#error capacity must be power of 2 >=512
#endif
/* CPU0 SPSC (producer background, consumer ISR). Counter wrap uses unsigned
 * difference; no locks around PCM. No allocation, no partial publish/read. */
typedef struct { za_word put,get; int32_t pcm[R14_CAP]; } r14_queue;
static inline void r14_q_init(r14_queue *q,uint32_t start){za_init(&q->put,start);za_init(&q->get,start);}
static inline unsigned r14_q_used(r14_queue *q){return za_load(&q->put)-za_load(&q->get);}
static inline int r14_q_write(r14_queue *q,const int32_t *in,unsigned n){
 uint32_t p=za_relaxed(&q->put),g=za_load(&q->get),used=p-g;
 if(!in||!n||used>R14_CAP||n>R14_CAP-used)return 0;
 for(unsigned i=0;i<n;i++)q->pcm[(p+i)&(R14_CAP-1)]=in[i];
 za_store(&q->put,p+n);return 1;
}
static inline int r14_q_read(r14_queue *q,int32_t *out,unsigned n){
 uint32_t g=za_relaxed(&q->get),p=za_load(&q->put),used=p-g;
 if(!out||!n||used>R14_CAP||n>used)return 0;
 for(unsigned i=0;i<n;i++)out[i]=q->pcm[(g+i)&(R14_CAP-1)];
 za_store(&q->get,g+n);return 1;
}
#endif

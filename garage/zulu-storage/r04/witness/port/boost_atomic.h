#ifndef BOOST_ATOMIC_H
#define BOOST_ATOMIC_H
#include <stdint.h>
/* R04 candidate: single CPU0 only (main loop + IRQ), never CPU1.
 * Host still uses the C11 atomics tested in R03. On Pi32v2, use the
 * documented platform nesting IRQ lock; do not hold it over PCM or I/O. */
#if defined(PLAT_HOST)
#include <stdatomic.h>
typedef _Atomic uint32_t za_word;
static inline uint32_t za_load(za_word *p){return atomic_load_explicit(p,memory_order_acquire);}
static inline uint32_t za_relaxed(za_word *p){return atomic_load_explicit(p,memory_order_relaxed);}
static inline void za_store(za_word *p,uint32_t v){atomic_store_explicit(p,v,memory_order_release);}
static inline void za_init(za_word *p,uint32_t v){atomic_init(p,v);}
#else
#include "plat.h"
typedef volatile uint32_t za_word;
static inline uint32_t za_load(za_word *p){
    uint32_t f=plat_lock();
    __asm__ volatile("" ::: "memory");
    uint32_t v=*p;
    __asm__ volatile("" ::: "memory");
    plat_unlock(f);return v;
}
static inline uint32_t za_relaxed(za_word *p){return za_load(p);}
static inline void za_store(za_word *p,uint32_t v){
    uint32_t f=plat_lock();
    __asm__ volatile("" ::: "memory");
    *p=v;
    __asm__ volatile("" ::: "memory");
    plat_unlock(f);
}
static inline void za_init(za_word *p,uint32_t v){*p=v;} /* quiescent only */
#endif
#endif

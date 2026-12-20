#ifndef ZULU_BOOST_MODE_H
#define ZULU_BOOST_MODE_H
#include "boost.h"
/* Garage candidate. Calls only from the storage worker, not UI/DSP.
   'quiescent' must be supplied by a future authenticated transport owner.
   Do not wire into production yet. */
typedef enum { ZBM_NORMAL, ZBM_MOUNTING, ZBM_READY, ZBM_ERROR } zbm_state;
typedef struct { zbm_state state; int last_error; } zbm;
void zbm_init(zbm *m);
int zbm_enter_usb(zbm *m,int quiescent);
int zbm_poll(zbm *m);
int zbm_leave(zbm *m,const zb_storage *z,int quiescent);
#endif

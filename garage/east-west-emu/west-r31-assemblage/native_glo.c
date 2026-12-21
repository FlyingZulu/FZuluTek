/* Native R15 coexistence diagnostic, main only; opaque fixture IDs, no owner ACK. */
#include "glo_r02.h"
#include "plat.h"
static glo_frame f;
static glo_target rows[4];
static glo_command queued;
static unsigned last;
volatile unsigned r31_ctrl_accepted,r31_ctrl_rejected,r31_ctrl_fail,r31_ctrl_peak,r31_ctrl_calls;
static bool accept(void *p,const glo_command *c){(void)p;queued=*c;f.last_accepted=c->request;r31_ctrl_calls++;return true;}
void r31_control_init(void){
 rows[0]=(glo_target){100,41,200,GLO_PLACE,GLO_POST,7};
 rows[1]=(glo_target){101,41,201,GLO_CLOCK,GLO_FREE,3};
 rows[2]=(glo_target){102,41,202,GLO_RESTART,1,3};
 rows[3]=(glo_target){103,301,203,GLO_SWING,50,0};
 f=(glo_frame){9,11,13,41,17,19,0,GLO_LIST,4,rows};last=0;
 if(!glo_frame_ok(&f))r31_ctrl_fail++;
}
void r31_control_tick(unsigned block){
 if(!block||block==last)return;
 last=block;uint32_t t=plat_ticks24();
 glo_kind k=(glo_kind)(block%3);
 glo_event e={GLO_ALGO,k,1,true,k==GLO_PLACE?GLO_PRE_M:k==GLO_CLOCK?GLO_SYNC:0,block,0};
 if(block%4==3)e=(glo_event){GLO_ALGO,GLO_SWING,1,false,0,block,0};
 glo_command c;
 if(glo_plan(&f,&e,&c)!=GLO_READY||!glo_route(&f,&c,accept,0)){r31_ctrl_fail++;return;}
 r31_ctrl_accepted++;
 unsigned n=r31_ctrl_calls;
 if(glo_route(&f,&c,accept,0))r31_ctrl_fail++;else r31_ctrl_rejected++;
 c.request++;c.epoch++;if(glo_route(&f,&c,accept,0))r31_ctrl_fail++;else r31_ctrl_rejected++;
 if(n!=r31_ctrl_calls||queued.request!=block)r31_ctrl_fail++;
 uint32_t dt=plat_ticks24()-t;if(dt>r31_ctrl_peak)r31_ctrl_peak=dt;
}

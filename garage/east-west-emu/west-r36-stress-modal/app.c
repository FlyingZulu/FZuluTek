#include "app.h"
void probe_init(void);
void probe_step(void);
void app_init(void){probe_init();}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
 (void)master_q12;for(uint32_t i=0;i<2*n;i++)lr[i]=0;if(plat_ms()>500u)probe_step();
}
void app_panic(void){}
void app_ui_init(void){lcd_fill(0,0,240,240,C_BLACK);}
void app_frame(void){}
void app_input_only(void){}
void app_say(const char*a,const char*b){(void)a;(void)b;}
int app_expect(const char*what,int*got){(void)what;(void)got;return 0;}

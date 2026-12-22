"""One independent bounded candidate: rearm after callback changes the credit."""
from prepare import edit
OLD_BATCH='''static void r40_batch(void){
    unsigned active=1;
    for(unsigned k=0;k<4u;k++){
        if(active){if(!r11_service())active=0;}
        if(active){if(!r11_service())active=0;}
        if(k<2u || active)r14_service();
        if(!active&&k>=1u)break;
    }
}
'''
NEW_BATCH='''static void r40_batch(void){
    unsigned active=1;
    uint32_t idle_epoch=0;
    for(unsigned k=0;k<4u;k++){
        if(active){
            /* Sample before failure, so an IRQ during the attempt cannot
             * conceal fresh credit. False rearm is safe and bounded. */
            idle_epoch=za_load(&blocks);
            if(!r11_service())active=0;
            if(active){if(!r11_service())active=0;}
        }
        if(k<2u || active)r14_service();
        if(!active&&za_load(&blocks)!=idle_epoch)active=1;
        if(!active&&k>=1u)break;
    }
}
'''
def transform_rearm(s):return edit(s,OLD_BATCH,NEW_BATCH)

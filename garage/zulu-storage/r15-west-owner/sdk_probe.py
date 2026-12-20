"""Instrument a COPY of the pinned SDK only. Optional cooperative device retry.
No guard bypass, USB host task, clock, ISR or audio modification.
"""
from pathlib import Path
import sys
p=Path(sys.argv[1]);mode=int(sys.argv[2])
f=p/'device/main_fm1.c';s=f.read_text()
a='void fm1_main(void)'
# use declaration before main function, verify actual match
print('main candidates',s.count(a))
# globals just before main-loop definition, which may have attributes
i=s.index('static void fm1_main(') if 'static void fm1_main(' in s else s.index(a)
s=s[:i]+'''static volatile uint32_t r15_usb_calls,r15_usb_max,r15_usb_begin,r15_usb_end,r15_usb_retries,r15_usb_up;
'''+s[i:]
a='        usb_retry(fm1_ms);'
# safe_main also calls retry; instrument only second main occurrence
assert s.count(a)==2
idx=s.rindex(a);s=s[:idx]+'''        {uint32_t t15=fm1_ticks();unsigned n15=usb.retries;
          usb_retry(fm1_ms);
          uint32_t end15=fm1_ticks(),d15=end15-t15;
          if(d15>r15_usb_max){r15_usb_max=d15;r15_usb_begin=t15;r15_usb_end=end15;}
          if(usb.retries!=n15)r15_usb_calls++;
          r15_usb_retries=usb.retries;r15_usb_up=usb.up;
        }'''+s[idx+len(a):]
f.write_text(s)
if mode==0:sys.exit(0)
f=p/'bsp/chip/usb.c';s=f.read_text()
a='static void usb_start(void)                             /* boot, or main-loop retry while usb.up == 0 */\n{\n    usb.timeouts = 0;\n    sie_index = 0xFFu;\n    fm1_usb_reset();                                    /* reset whatever the ROM left */\n    fm1_delay_ms(25);\n    fm1_usb_attach(ep0buf);'
b='''/* R15 Garage candidate: preserve sequence; reset and attach remain main-loop
 * operations. Only the 25ms settlement delay is nonblocking on retry.
 * Boot/safe boot keep the original synchronous path. */
static uint8_t r15_usb_pending;
static uint32_t r15_usb_reset_tick;
static volatile uint32_t r15_retry_begin_count,r15_retry_attach_count,r15_retry_cancel_count,r15_retry_min_ticks=UINT32_MAX,r15_retry_max_ticks;
static void r15_usb_begin_reset(void){
    usb.timeouts = 0;
    sie_index = 0xFFu;
    fm1_usb_reset();
}
static void r15_usb_finish_start(void){
    fm1_usb_attach(ep0buf);'''
assert s.count(a)==1;s=s.replace(a,b)
a='''    usb.up = usb.timeouts < 3u;                         /* a dead SIE leaves USB off */
}'''
b=a+'''
static void usb_start(void){
    r15_usb_pending=0;
    r15_usb_begin_reset();
    fm1_delay_ms(25);
    r15_usb_finish_start();
}
'''
assert s.count(a)==1;s=s.replace(a,b)
a='''#if FELUCCA_USB_HOST
    if (uh.on)
        return;
#endif
    if (usb.up || usb.detached || now_ms - usb_retry_ms < 1000u)
        return;
    usb_retry_ms = now_ms;
    usb.retries++;
    usb_start();'''
b='''#if FELUCCA_USB_HOST
    if (uh.on || uh.want) {
        if(r15_usb_pending)r15_retry_cancel_count++;
        r15_usb_pending=0;return;
    }
#endif
    if(usb.up || usb.detached){
        if(r15_usb_pending)r15_retry_cancel_count++;
        r15_usb_pending=0;return;
    }
    if(r15_usb_pending){
        uint32_t waited=fm1_ticks()-r15_usb_reset_tick;
        if(waited < 25000u*FM1_TICKS_PER_US)return;
        if(waited<r15_retry_min_ticks)r15_retry_min_ticks=waited;
        if(waited>r15_retry_max_ticks)r15_retry_max_ticks=waited;
        r15_usb_pending=0;r15_retry_attach_count++;
        r15_usb_finish_start();return;
    }
    if(now_ms-usb_retry_ms<1000u)return;
    usb_retry_ms=now_ms;usb.retries++;
    r15_usb_begin_reset();
    r15_usb_reset_tick=fm1_ticks();r15_usb_pending=1;r15_retry_begin_count++;'''
assert s.count(a)==1;s=s.replace(a,b)
# explicit detach cancels, even if an external call happens before next main-loop pass
a='static void usb_detach(void)\n{\n    usb.detached = 1;'
b='static void usb_detach(void)\n{\n    if(r15_usb_pending)r15_retry_cancel_count++;r15_usb_pending=0;\n    usb.detached = 1;'
assert s.count(a)==1;s=s.replace(a,b)
f.write_text(s)

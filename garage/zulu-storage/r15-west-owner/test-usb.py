"""Compile the actual extracted SDK retry functions against fake SIE.
Control flow qualification, not USB hardware or bus qualification."""
import sys,subprocess,tempfile,pathlib,os
p=pathlib.Path(sys.argv[1])/'bsp/chip/usb.c';s=p.read_text()
a=s.index('static uint8_t r15_usb_pending;')
b=s.index('#if FELUCCA_CDC',a)
excerpt=s[a:b]
stub=r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define FELUCCA_USB_HOST 1
#define FM1_TICKS_PER_US 24u
#define RING_PUBLISH() do{}while(0)
enum {S_POWER,S_INTRUSBE,S_INTRTX1E,S_INTRTX2E,S_INTRRX1E,S_INTRRX2E};
static struct {unsigned timeouts,up,detached,retries;} usb;
static struct {unsigned on,want;} uh;
static unsigned sie_index,usb_retry_ms,reset,attach,delay,off,hostend,write,dead=1;
static uint32_t ticks;
static unsigned char ep0buf[64];
static uint32_t fm1_ticks(void){return ticks;}
static void fm1_usb_reset(void){reset++;}
static void fm1_usb_attach(void *p){assert(p==ep0buf);attach++;}
static void fm1_delay_ms(unsigned n){assert(n==25);delay++;ticks+=n*24000u;}
static void sie_wr(unsigned a,unsigned b){(void)a;(void)b;write++;if(dead)usb.timeouts++;}
static void fm1_usb_ep_enable(unsigned m){assert(m==0x1f);}
static void fm1_usb_off(void){off++;}
static void uh_session_end(void){hostend++;}
'''
tests=r'''
int main(void){
 usb_start(); assert(reset==1&&attach==1&&delay==1&&!usb.up&&write==6); // original boot
 usb_retry(999);assert(reset==1);
 ticks=UINT32_MAX-200000u;usb_retry(1000);assert(reset==2&&attach==1&&r15_usb_pending);
 ticks+=599999;usb_retry(1024);assert(attach==1&&r15_usb_pending);
 ticks++;usb_retry(1025);assert(attach==2&&!r15_usb_pending&&r15_retry_min_ticks==600000);
 usb_retry(1999);assert(reset==2);
 usb_retry(2000);assert(r15_usb_pending&&reset==3);
 uh.want=1;usb_retry(2020);assert(!r15_usb_pending&&r15_retry_cancel_count==1&&attach==2);
 ticks+=1000000;uh.want=0;usb_retry(2999);assert(attach==2);
 usb_retry(3000);assert(reset==4&&r15_usb_pending);
 uh.on=1;usb_retry(3010);assert(!r15_usb_pending&&r15_retry_cancel_count==2);
 uh.on=0;usb_retry(4000);assert(r15_usb_pending&&reset==5);
 uh.on=1;usb_detach();assert(!r15_usb_pending&&usb.detached&&off==1&&hostend==1&&!uh.on&&r15_retry_cancel_count==3);
 ticks+=600000;usb_retry(5000);assert(reset==5&&attach==2);
 usb.detached=0;usb_retry(5000);assert(reset==6&&r15_usb_pending);
 usb.up=1;usb_retry(5010);assert(!r15_usb_pending&&r15_retry_cancel_count==4);
 usb.up=0;usb_retry(6000);assert(reset==7&&r15_usb_pending);
 dead=0;ticks+=600000;usb_retry(6025);assert(attach==3&&usb.up&&r15_retry_attach_count==2);
 usb_retry(7000);assert(reset==7&&attach==3&&r15_retry_begin_count==6&&delay==1);
 puts("PASS: boot synchronous; 999/1000ms retry; 24MHz counter wrap; >=25ms; host want/on; explicit detach; up cancellation; reconnect. Fake SIE only.");
}
'''
with tempfile.TemporaryDirectory() as d:
 f=pathlib.Path(d)/'test.c';f.write_text(stub+excerpt+tests)
 for opts in [['-O2'],['-O1','-g','-fsanitize=address,undefined','-fno-pie','-no-pie']]:
  exe=str(f.with_suffix(''));subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Wno-misleading-indentation',*opts,str(f),'-o',exe],check=True);subprocess.run([exe],check=True,env={**os.environ,"ASAN_OPTIONS":"detect_leaks=0","UBSAN_OPTIONS":"halt_on_error=1"})

def instrument(s,m,e):
    if m=='trace-gap':
        s=e(s,'static unsigned r11_service(void){','''static volatile uint32_t z45gap[4][8];
static unsigned blocked45,slot45;
static unsigned r11_service(void){''')
        return e(s,'r11_stall_hits++;return 0;}','''if(!blocked45&&slot45<4){
            volatile uint32_t *p=z45gap[slot45];
            blocked45=1;p[0]=plat_ticks24();p[1]=phase;p[2]=r08_count;
            p[3]=(storage.reader[0].ring.put-storage.reader[0].ring.get)/2;
        }
        r11_stall_hits++;return 0;}
    if(blocked45&&slot45<4){
        volatile uint32_t *p=z45gap[slot45++];
        p[4]=plat_ticks24();p[5]=phase;p[6]=r08_count;
        p[7]=(storage.reader[0].ring.put-storage.reader[0].ring.get)/2;blocked45=0;
    }''')
    assert m in ('trace-wall','trace-render')
    anchor='static unsigned mem_service(void){'
    s=e(s,anchor,'''/* Diagnostic image only. Row per observed recovery. */
static volatile uint32_t z45[4][21],z45_render;
static unsigned zw,blocked,mask;
static uint32_t origin,render0,media0;
static void z45_published(unsigned owner){
    if(!(mask&(1u<<owner)))return;
    uint32_t now=plat_ticks24(),inside=z45_render;
    volatile uint32_t *p=z45[zw];
    p[owner]=now-origin;
    p[5+owner]=inside-render0;
    p[15]+=now-media0;
    p[20]=r08_count-p[19];
    mask&=~(1u<<owner);
    if(!mask)zw++;
}
'''+anchor)
    s=e(s,'    if(R11_POLICY){','''    if(mask==31u){
        for(unsigned j=0;j<4;j++)z45[zw][10+j]=reserve_used[j]/2u;
        z45[zw][14]=(r->cap-rec)/4u;
    }
    if(R11_POLICY){''')
    s=e(s,'        return q;\n    }\n    if(r32_finished)return 0;','        z45_published(4);return q;\n    }\n    if(r32_finished)return 0;')
    s=e(s,'r09_next=(t+1)%tracks;return q;','r09_next=(t+1)%tracks;z45_published(t);return q;')
    s=e(s,'r11_stall_hits++;return 0;}','''if(!blocked&&zw<4){blocked=1;z45[zw][18]=plat_ticks24();}
        r11_stall_hits++;return 0;}
    if(blocked&&zw<4){
        blocked=0;mask=31u;origin=plat_ticks24();render0=z45_render;
        z45[zw][18]=origin-z45[zw][18];z45[zw][19]=r08_count;
    }
    if(mask)media0=plat_ticks24();''')
    s=e(s,'if(k<2u || active)r14_service();','''if(k<2u || active){
            if(mask){uint32_t a=plat_ticks24();r14_service();z45[zw][16]+=plat_ticks24()-a;}
            else r14_service();
        }''')
    lcd='lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);'
    s=e(s,lcd,'if(mask){uint32_t a=plat_ticks24();'+lcd+'z45[zw][17]+=plat_ticks24()-a;}else '+lcd)
    if m=='trace-render':
        s=e(s,'if(whole>139264u)r09_whole_over++;','if(whole>139264u)r09_whole_over++;z45_render+=whole;')
    return s

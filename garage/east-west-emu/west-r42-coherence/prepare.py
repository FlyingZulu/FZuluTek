"""WEST R42 native diagnostic candidates; exact R40 parent verified via R41 pins."""
from pathlib import Path
import argparse,hashlib,shutil,json
HERE=Path(__file__).resolve().parent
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
def edit(s,a,b):
    if s.count(a)!=1: raise ValueError(f'anchor {s.count(a)}: {a[:80]}')
    return s.replace(a,b)
def transform(s,mode):
    if mode.startswith('front'):
        # 8 max media attempts and 4 SRC; at least 2 SRC opportunities.
        # Move attempts, do not add attempts or use the blackout schedule.
        front=int(mode[-1]);assert front in (3,4,5)
        # 3: 3,2,2,1 ; 4: 4,2,1,1 ; 5: 5,1,1,1
        tail={3:'k<3u?2u:1u',4:'k==1u?2u:1u',5:'1u'}[front]
        batch=f'''static void r40_batch(void){{
    unsigned active=1;
    for(unsigned k=0;k<4u;k++){{
        unsigned n=k==0u?{front}u:({tail});
        for(unsigned j=0;j<n&&active;j++){{if(!r11_service())active=0;}}
        if(k<2u || active)r14_service();
        if(!active&&k>=1u)break;
    }}
}}
'''
        return edit(s,OLD_BATCH,batch)
    if mode in ('tie-reader','urgent8tie'):
        # On exactly equal normalized reserve, serve the cheaper mono reader
        # first. REC must be served as soon as its margin is strictly lower.
        # No starvation assumption: verify identical REC accounting natively.
        if mode=='urgent8tie':s=transform(s,'urgent8')
        return edit(s,'r->cap-rec<=2u*low','r->cap-rec<2u*low')
    if mode in ('urgent8eq512','urgent8eq256'):
        # Independent comparison against R40. First use the exact urgent8
        # scheduling transform, then normalize max quantum by frames for
        # at-risk streams only (not the same number of bytes mono/stereo).
        s=transform(s,'urgent8')
        frames=512 if mode.endswith('512') else 256
        s=edit(s,'unsigned q=2048u;while(q>rec||q>r->cap-r->get_off)q>>=1;',
            f'unsigned q=(r->cap-rec<=4u*(2205u+512u))?{frames*4}u:2048u;while(q>rec||q>r->cap-r->get_off)q>>=1;')
        return edit(s,'unsigned q=2048u;while(q>room||q>r->cap-r->put_off)q>>=1;',
            f'unsigned q=(reserve_used[t]<=2u*(2205u+512u))?{frames*2}u:2048u;while(q>room||q>r->cap-r->put_off)q>>=1;')
    if mode in ('urgent5','urgent6','urgent8'):
        # Diagnostic bit 0 is free in the sector-multiple quantum. Only the
        # batch caller inspects it; priming and final drain ignore the return.
        # Mark urgency from the selected ring's already coherent snapshot.
        count=int(mode[-1])
        s=edit(s,'        return q;\n    }\n    if(r32_finished)return 0;', 
            '        return q | (unsigned)(r->cap-rec<=4u*(2205u+512u));\n    }\n    if(r32_finished)return 0;')
        s=edit(s,'r09_next=(t+1)%tracks;return q;',
            'r09_next=(t+1)%tracks;return q | (unsigned)(reserve_used[t]<=2u*(2205u+512u));')
        batch=f'''static void r40_batch(void){{
    unsigned active=1,left=8u;
    for(unsigned k=0;k<4u;k++){{
        unsigned n=2u;
        for(unsigned j=0;j<n&&active&&left;j++){{
            unsigned done=r11_service();left--;
            if(!done){{active=0;break;}}
            if(k==0u&&(done&1u))n={count}u;
        }}
        if(k<2u || active)r14_service();
        if((!active||!left)&&k>=1u)break;
    }}
}}
'''
        return edit(s,OLD_BATCH,batch)
    if mode=='balanced':
        # Scheduling urgency threshold is based on existing guard + two
        # callbacks; never change pressure classification. Same cap 2048.
        s=edit(s,'unsigned q=2048u;while(q>rec||q>r->cap-r->get_off)q>>=1;',
            'unsigned q=(r->cap-rec<=4u*(2205u+512u))?1024u:2048u;while(q>rec||q>r->cap-r->get_off)q>>=1;')
        return edit(s,'unsigned q=2048u;while(q>room||q>r->cap-r->put_off)q>>=1;',
            'unsigned q=(reserve_used[t]<=2u*(2205u+512u))?512u:2048u;while(q>room||q>r->cap-r->put_off)q>>=1;')
    if mode in ('slice1','slice4'):
        # Same 240x16 dirty rect, different strip size only.
        anchor='#define R11_SLICE 2u'
        if s.count(anchor)!=2:raise ValueError('strip anchor mismatch')
        return s.replace(anchor,f'#define R11_SLICE {mode[-1]}u')
    if mode=='prestrip':
        return edit(s,'''        lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);
        r11_lcd_calls++;
        if(R11_SLICE<16){r40_batch();}''','''        if(R11_SLICE<16){r40_batch();}
        lcd_fill(0,y,240,R11_SLICE,(r09_draws&1u)?C_BLACK:APP_SPLASH_RGB);
        r11_lcd_calls++;''')
    raise ValueError(mode)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('witness',type=Path);p.add_argument('destination',type=Path)
    p.add_argument('case');p.add_argument('mode',choices=('front3','front4','front5','balanced','prestrip','urgent5','urgent6','urgent8','slice1','slice4','urgent8eq512','urgent8eq256','tie-reader','urgent8tie'))
    a=p.parse_args()
    base,dst=a.witness,a.destination
    if dst.exists() or base.resolve() in dst.resolve().parents:raise ValueError('fresh destination outside witness required')
    apps=json.loads((HERE/'R40-APP-PINS.json').read_text())
    pins={n.removeprefix('./'):h for h,n in (ln.split() for ln in (HERE/'R39-PINS.sha256').read_text().splitlines())}
    if a.case not in apps:
        apps=json.loads((HERE/'R42-NEW-APP-PINS.json').read_text())
    pins['app.c']=apps[a.case]
    names=set()
    for f in base.rglob('*'):
        rel=f.relative_to(base)
        if any(x in ('build','web') for x in rel.parts):continue
        if f.is_symlink():raise ValueError(f'symlink {rel}')
        if f.is_file():names.add(str(rel))
    assert names==set(pins),(names-set(pins),set(pins)-names)
    for f,h in pins.items():assert hashlib.sha256((base/f).read_bytes()).hexdigest()==h,f
    new=transform((base/'app.c').read_text(),a.mode)
    shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
    (dst/'app.c').write_text(new)
    for f,h in pins.items():
        if f!='app.c': assert hashlib.sha256((dst/f).read_bytes()).hexdigest()==h,f
    print(a.mode,a.case,hashlib.sha256((dst/'app.c').read_bytes()).hexdigest())
if __name__=='__main__':main()

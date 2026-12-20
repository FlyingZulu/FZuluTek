from pathlib import Path
import shutil,sys
p=Path(sys.argv[1]);mode=int(sys.argv[2])
shutil.copyfile(Path(__file__).with_name('hot.c'),p/'east'/'hot.c')
f=p/'app.c';s=f.read_text()
a='static int32_t signed_pcm'
i=s.index(a);s=s[:i]+'''unsigned r15_mix4(const uint8_t pcm[4][512],uint8_t *capture,int32_t *lr,unsigned b,uint32_t master,unsigned empty);
void r15_refill(uint8_t *dst,unsigned put,unsigned t);
uint32_t r15_hash_page(uint32_t h,const uint8_t *data);
'''+s[i:]
if mode&1:
 a='    for(i=0;i<n;i++){\n        int32_t s=0;'
 assert s.count(a)==1;s=s.replace(a,'    if(tracks==4&&n==256u)bad=r15_mix4(render_pcm,capture_pcm,lr,b,master_q12,empty);\n    else for(i=0;i<n;i++){\n        int32_t s=0;')
if mode&2:
 start=s.index('        for(unsigned k=0;k<R09_QUANTUM/512;k++){')
 end=s.index('\n        r->put_off',start)
 s=s[:start]+'        r15_refill(r->bytes+r->put_off,put,t);'+s[end:]
if mode&4:
 a='for(unsigned i=0;i<R09_QUANTUM;i++)h=(h^storage.staging[i])*16777619u;'
 assert s.count(a)==1;s=s.replace(a,'h=r15_hash_page(h,storage.staging);')
f.write_text(s)

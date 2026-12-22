import sys,importlib.util, pathlib
root,base,out,case,mode=sys.argv[1:]
p=pathlib.Path(root)/'prepare-r43.py'
spec=importlib.util.spec_from_file_location('r43',p)
r=importlib.util.module_from_spec(spec);spec.loader.exec_module(r)
e=r.edit
def transform(s,m):
    if m=='base':return s
    if m.startswith('trace-'):
        from trace45 import instrument
        return instrument(s,m,e)
    if m in ('selected','selected-five'):
        # Report urgency only for the endpoint selected by the original arbitration.
        # All consumers of mem_service in this witness test nonzero or ignore it.
        s=e(s,'        return q;\n    }\n    if(r32_finished)return 0;','''        return q | (unsigned)(r->cap-rec<=4u*(2205u+256u));
    }
    if(r32_finished)return 0;''')
        s=e(s,'r09_next=(t+1)%tracks;return q;','r09_next=(t+1)%tracks;return q | (unsigned)(reserve_used[t]<=2u*(2205u+256u));')
        body='''static void r40_batch(void){
    unsigned v=1,due=0;
    for(unsigned k=0;k<4u;k++){
        if(v)v=r11_service();
        if(v)v=r11_service();
        if(k<2u || v)due++;
        if(!(v&1u)||k>=2u){while(due){r14_service();due--;}}
        if(!v&&k>=1u)break;
    }
}'''
        if m=='selected-five':
            body=body.replace('        if(v)v=r11_service();','''        if(v)v=r11_service();
        if(k==2u){while(due){r14_service();due--;}}''',1)
        return e(s,r.BATCH,body)
    if m in ('rescue','rescue-small'):
        # Keep r11_service byte return for all callers except batch via separate result.
        s=e(s,'static unsigned mem_service(void){','static unsigned mem_service_inner(unsigned *risk){')
        s=e(s,'    if(R11_POLICY){','''    if(risk && tracks==4u && !r32_finished){
        *risk=(r->cap-rec<=4u*(2205u+256u));
        for(unsigned j=0;j<4;j++)if(reserve_used[j]<=2u*(2205u+256u))*risk=1;
    }
    if(R11_POLICY){''')
        if m=='rescue-small':
            s=e(s,r.REC,r.REC.replace('2048u','(risk&&*risk?1024u:2048u)'))
            s=e(s,r.READ,r.READ.replace('2048u','(risk&&*risk?512u:2048u)'))
        s=e(s,'static unsigned r11_service(void){','''static unsigned mem_service(void){return mem_service_inner(0);}
static unsigned service_inner(unsigned *risk){''')
        s=e(s,'unsigned done=mem_service();','unsigned done=mem_service_inner(risk);')
        s=e(s,r.BATCH,'''static unsigned r11_service(void){return service_inner(0);}
static void r40_batch(void){
    unsigned active=1,risk=0,due=0;
    for(unsigned k=0;k<4u;k++){
        if(active&&!service_inner(&risk))active=0;
        if(active&&!service_inner(&risk))active=0;
        if(k<2u || active)due++;
        if(!active||!risk||k>=2u){while(due){r14_service();due--;}}
        if(!active&&k>=1u)break;
    }
}''')
        return s
    assert m in ('credit','group','pair')
    # One period of relief per endpoint while less than three blocks above WARN.
    s=e(s,r.REC,r.REC.replace('2048u','(!r32_finished && r->cap-rec<=4u*(2205u+3u*256u)?1024u:2048u)'))
    s=e(s,r.READ,r.READ.replace('2048u','(r09_ready && reserve_used[t]<=2u*(2205u+3u*256u)?512u:2048u)'))
    if m=='group':
        s=e(s,r.BATCH,'''static void r40_batch(void){
    unsigned active=1;
    for(unsigned k=0;k<8u;k++){
        if(active&&!r11_service())active=0;
        if(k>=4u && (k<6u||active))r14_service();
        if(!active&&k>=5u)break;
    }
}''')
    if m=='pair':
        s=e(s,r.BATCH,'''static void r40_batch(void){
    unsigned active=1;
    for(unsigned k=0;k<4u;k++){
        unsigned n=k==0?3u:k==3?1u:2u;
        while(active&&n--)if(!r11_service())active=0;
        if(k<2u||active)r14_service();
        if(!active&&k>=1u)break;
    }
}''')
    return s
r.transform=transform
sys.argv=[sys.argv[0],base,out,case,mode]
r.main()

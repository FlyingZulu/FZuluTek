from pathlib import Path
src=Path('g/test-host.py').read_text()
src=src.replace("D=Path(__file__).resolve().parent","D=Path('g').resolve()")
src=src[:src.index('modes=[')]+"modes=['base','credit','group','pair','rescue','rescue-small','selected','selected-five']\n"+src[src.index('if len(sys.argv)>3:'):]
src=src.replace('src=r43.transform(s,mode)',"""src=Path('runs',mode+'-p900','witness','app.c').read_text()
 assert src[src.index('void app_render('):]==s[s.index('void app_render('):]""")
src=src.replace("function(src,'mem_service')","media(src,mode)")
def media(code,mode):
    if not mode.startswith('rescue'):return function(code,'mem_service')
    return function(code,'mem_service_inner')+"""
static unsigned mem_service(void){unsigned risk=0;return mem_service_inner(&risk);}
static unsigned service_inner(unsigned *risk){unsigned v=r11_service();*risk=v&1u;return v;}
"""
exec(compile(src,'test-host-adapted','exec'))

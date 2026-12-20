from pathlib import Path
import sys
p=Path(sys.argv[1])/'port/boost.c';s=p.read_text()
old='if(!ok||f_rename(r->partial,r->final)!=FR_OK)return ZB_IO;'
new='''if(!ok||f_rename(r->partial,r->final)!=FR_OK){
        /* Publication failure persists after close until a successful
           explicit new open. Caller can distinguish it from OK. */
        za_store(&r->failed,1);return ZB_IO;
    }'''
assert old in s;s=s.replace(old,new);p.write_text(s)

from pathlib import Path
import sys
p=Path(sys.argv[1])/'app.c';s=p.read_text()
a='if(!r14_ready())return;';b='if(!r14_ready()||r09_draws<6u)return;'
assert s.count(a)==1;s=s.replace(a,b)
a='if(za_load(&running)){\n    r09_draws++;';b='if(r09_ready){\n    r09_draws++;'
assert s.count(a)==1;s=s.replace(a,b)
p.write_text(s)

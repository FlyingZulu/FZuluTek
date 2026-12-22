"""Compact fused 5+1 diagnostic after prepare-fused (never edit canonical source).
Remove unused separate probe paths and allocate only active worker lane/term.
The arithmetic, checksum, ordering, private controls and budget policy are unchanged."""
from pathlib import Path
import sys
p=Path(sys.argv[1])/'modalprobe/modal-probe.c';s=p.read_text()
a=s.index('static void r37_worker(');b=s.index('static unsigned r37_check(',a)
s=s[:a]+s[b:]
a=s.index('static void r37_reduce_local(');b=s.index('static unsigned r37_note(',a)
s=s[:a]+s[b:]
a=s.index('static unsigned iteration;');b=s.index('/* One actual CPU2 dispatch:',a)
s=s[:a]+'void r37_joint_init(void){r37_crc_init();}\n'+s[b:]
assert s.count('lane l[3];pair term[R37_CHUNK][3];')==1
s=s.replace('lane l[3];pair term[R37_CHUNK][3];','lane l[1];pair term[R37_CHUNK][1];')
# No inactive worker lanes to maintain; meta CRC and seal use actual extents.
p.write_text(s)

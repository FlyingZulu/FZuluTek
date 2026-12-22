"""Generate alternate guarded tranche length from inline R37 variant. Separate RAM and timing."""
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:3]);n=int(sys.argv[3]);assert n in (64,128,279)
s=a.read_text();assert s.count('R37_CHUNK=64')==1
b.write_text(s.replace('R37_CHUNK=64','R37_CHUNK='+str(n)))

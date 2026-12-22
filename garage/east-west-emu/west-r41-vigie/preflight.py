"""Refuse missing or different archived environment pins. Four pins != full SDK provenance."""
import hashlib,sys
from pathlib import Path
from prepare import HERE
def check(sdk,rt):
    pins={}
    for line in (HERE/'ENV-PINS.sha256').read_text().splitlines():
        h,p=line.split()
        if 'toolchain/' in p:q=rt/p.split('toolchain/',1)[1]
        elif 'sdk-coop/' in p:q=sdk/p.split('sdk-coop/',1)[1]
        else: raise ValueError(f'unknown pin {p}')
        if not q.is_file() or hashlib.sha256(q.read_bytes()).hexdigest()!=h:
            raise ValueError(f'REFUS ENV PIN {q}')
        pins[str(q)]=h
    return pins
if __name__=='__main__':
    pins=check(Path(sys.argv[1]),Path(sys.argv[2]))
    for p,h in pins.items():print(f'{h}  {p}')
    print('Four archived pins verified; full SDK provenance still requires owner manifest.',file=sys.stderr)

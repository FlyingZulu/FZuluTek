"""Generate one isolated R41 candidate; exact archived R40 pins mandatory."""
from pathlib import Path
import argparse, hashlib, json, shutil
HERE=Path(__file__).resolve().parent
OLD='''uint32_t reserve_used[4],rec;
    uint32_t irq=plat_lock();__asm__ volatile("":::"memory");
    rec=r->put-r->get;
    for(unsigned t=0;t<tracks;t++){zb_ring *q=&storage.reader[t].ring;reserve_used[t]=q->put-q->get;}
    __asm__ volatile("":::"memory");plat_unlock(irq);'''
NEW='''uint32_t reserve_used[4],rec,owner_put[4];
    /* R41 CPU0-only: reader put and REC get owned by this foreground.
     * Their values remain stable even if the audio IRQ preempts us.
     * Capture every IRQ-owned cursor at one locked instant. */
    uint32_t owner_rec_get=r->get;
    for(unsigned t=0;t<tracks;t++)owner_put[t]=storage.reader[t].ring.put;
    uint32_t irq=plat_lock();__asm__ volatile("":::"memory");
    rec=r->put;
    for(unsigned t=0;t<tracks;t++)reserve_used[t]=storage.reader[t].ring.get;
    __asm__ volatile("":::"memory");plat_unlock(irq);
    rec-=owner_rec_get;
    for(unsigned t=0;t<tracks;t++)reserve_used[t]=owner_put[t]-reserve_used[t];'''
def edit(s,a,b):
    if s.count(a)!=1: raise ValueError(f"anchor count {s.count(a)}, expected 1: {a[:80]}")
    return s.replace(a,b)
def transform(s):
    return edit(s,OLD,NEW)
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def load_pins(case):
    apps=json.loads((HERE/'R40-APP-PINS.json').read_text())
    if case not in apps: raise ValueError("case not archived in R40")
    pins={name.removeprefix('./'):digest for digest,name in
          (line.split() for line in (HERE/'R39-PINS.sha256').read_text().splitlines())}
    pins['app.c']=apps[case]
    return pins
def check(base,pins):
    for name,digest in pins.items():
        p=base/name
        if not p.is_file() or sha(p)!=digest: raise ValueError(f"REFUS PIN {name}")
def check_inventory(base,pins):
    names=set()
    for p in base.rglob('*'):
        rel=p.relative_to(base)
        if any(part in ('build','web') for part in rel.parts):continue
        if p.is_symlink():raise ValueError(f"REFUS SYMLINK {rel}")
        if p.is_file():names.add(str(rel))
    if names!=set(pins):raise ValueError(f"REFUS INVENTORY extra={names-set(pins)} missing={set(pins)-names}")
def make(base,dst,case,mode="snapshot"):
    pins=load_pins(case)
    if dst.exists() or dst.resolve()==base.resolve() or base.resolve() in dst.resolve().parents:
        raise ValueError("destination must be absent and outside witness")
    check(base,pins)
    check_inventory(base,pins)
    s=(base/'app.c').read_text()
    if mode=="trace":
        from diagnostic import transform_trace
        changed=transform_trace(s,case)
    elif mode=="rearm":
        from rearm import transform_rearm
        changed=transform_rearm(s)
    elif mode=="snapshot": changed=transform(s)
    else: raise ValueError("unknown mode") # fail before copying
    shutil.copytree(base,dst,ignore=shutil.ignore_patterns('build','web'))
    (dst/'app.c').write_text(changed)
    check(dst,{k:v for k,v in pins.items() if k!='app.c'})
    check_inventory(dst,pins)
    print(f"R41 candidate {case}; only pinned app.c differs: {sha(dst/'app.c')}")
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('witness',type=Path);p.add_argument('destination',type=Path);p.add_argument('case')
    p.add_argument("--mode",choices=("snapshot","trace","rearm"),default="snapshot")
    a=p.parse_args()
    make(a.witness,a.destination,a.case,a.mode)

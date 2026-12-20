#!/usr/bin/env python3
"""Verify complete downloaded SDK trees. Inputs: downloaded tree JSON + extracted root.
No network, no firmware installation. Compare pins, archive hashes and Git blobs."""
import sys,json,pathlib,hashlib
p=pathlib.Path(sys.argv[1])
pins=[
 ("tree-base.json","fm1-base","fm1-base.tar.gz","3a1320992d02fc030cc195558d0dfad0368e1085","6baaf3ce8d6dafafa4cab97e9c404ed8dba0ee6818781499876a2f0619133d0c",686),
 ("tree-bsp.json","fm1-base/bsp","bsp.tar.gz","033f8279df35af942973964fae01872be12759a1","86aee842e71033fd35e6b63e5131c7e71d9ad655cd45308cb2799b16e2edb0a4",147)]
for tree,root,archive,commit,sha,count in pins:
    t=json.loads((p/tree).read_text()); assert not t["truncated"] and t["sha"]==commit
    assert hashlib.sha256((p/archive).read_bytes()).hexdigest()==sha
    blobs=[x for x in t["tree"] if x["type"]=="blob"]; assert len(blobs)==count
    for b in blobs:
        f=p/root/b["path"];d=str(f.readlink()).encode() if f.is_symlink() else f.read_bytes()
        assert len(d)==b["size"] and hashlib.sha1(b"blob "+str(len(d)).encode()+b"\0"+d).hexdigest()==b["sha"],str(f)
    if tree=="tree-base.json":
        assert any(x["path"]=="bsp" and x["type"]=="commit" and x["sha"]==pins[1][3] for x in t["tree"])
    print("PASS",commit,count)

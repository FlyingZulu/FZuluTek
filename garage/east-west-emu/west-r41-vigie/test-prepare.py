"""Positive fixture ONLY from archived generator anchor; no native witness claim."""
import tempfile
from pathlib import Path
from prepare import OLD,NEW,transform,make,load_pins
assert transform("prefix\n"+OLD+"\nsuffix")=="prefix\n"+NEW+"\nsuffix"
for source in ('missing',OLD+'\n'+OLD):
    try:transform(source)
    except ValueError:pass
    else:raise AssertionError("incorrect anchor admitted")
with tempfile.TemporaryDirectory() as td:
    base=Path(td)/'source';base.mkdir();(base/'app.c').write_text(OLD)
    dst=Path(td)/'target'
    before=(base/'app.c').read_bytes()
    try:make(base,dst,'bounded2048-s2-p900')
    except ValueError as e:assert 'REFUS PIN' in str(e)
    else:raise AssertionError("mock admitted")
    assert not dst.exists() and (base/'app.c').read_bytes()==before
assert len(load_pins('bounded2048-s2-p900'))>40
print("PASS: unique anchor, absence/duplicate refused, mock source pin refused, no output or input mutation")

"""Generate an enlarged copy of the upstream TEST MODEL only (MPL-2.0).
The two modified fields are capacity and READ CAPACITY reply high bytes.
Original source stays intact. The genuine platform code is unchanged."""
from pathlib import Path
p=Path('upstream/tests/usbdisk_test.c')
s=p.read_text()
a='#define UM_BLOCKS 4096u'
b='um.data[2] = (uint8_t)((UM_BLOCKS - 1u) >> 8),'
assert s.count(a)==s.count(b)==1
s=s.replace(a,'#define UM_BLOCKS 131072u').replace(b,'um.data[0] = (uint8_t)((UM_BLOCKS - 1u) >> 24), um.data[1] = (uint8_t)((UM_BLOCKS - 1u) >> 16), '+b)
p.with_name('zulu_capacity_model.c').write_text(s)

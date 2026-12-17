"""Reproducible current UI fixture: R05 hand + R11 binary Tools + validated VU."""
from pathlib import Path
import re, shutil
here=Path(__file__).resolve().parent
r05=here.parent/'ui-harmonisation-05'
r11=here.parent/'ui-harmonisation-11'
status=here.parent/'ui-status-integration'
out=here/'out'/'src';out.mkdir(parents=True,exist_ok=True)
for f in ['zulu_ui_common.c','zulu_ui_common.h','test_common.c','run.sh']:
    shutil.copyfile(r05/f,out/f)
rows=(r11/'mini_rows.txt').read_text().splitlines()
assert len(rows)==20 and all(len(r)==20 and set(r)<=set('.#') for r in rows)
bits=[sum((c=='#')<<(19-x) for x,c in enumerate(row)) for row in rows]
original=(r05/'zulu_ui_assets.h').read_text()
pattern=r'(static const uint32_t zu_icon_tools\[\] = \{).*?(\};)'
new,n=re.subn(pattern,lambda m:m.group(1)+'\n  '+','.join(map(str,bits))+',\n'+m.group(2),original,flags=re.S)
assert n==1 and new!=original
assert re.sub(pattern,r'\1\2',new,flags=re.S)==re.sub(pattern,r'\1\2',original,flags=re.S)
(out/'zulu_ui_assets.h').write_text(new)
for f in ['zulu_vu_trace.c','header_fixture.h']:
    shutil.copyfile(status/f,out/f)
v=(status/'zulu_vu_trace.h').read_text()
assert v.count('#include "status_surface.h"')==1
(out/'zulu_vu_trace.h').write_text(v.replace('#include "status_surface.h"','#include "zulu_ui_common.h"'))
shutil.copyfile(here/'test_vu.c',out/'test_vu.c')
print('PASS: original atlas R05 unchanged except 20 R11 Tools rows; VU shares surface API and RGB565 converter.')

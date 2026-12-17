from pathlib import Path
from PIL import Image
import numpy as np
for side in ('east','west'):
 root=Path('.build')/side/'shots'; ref=Path('baseline')/root
 files=sorted(root.glob('*.png')); assert len(files)==28
 for f in files:
  a=np.array(Image.open(ref/f.name).convert('RGB')); b=np.array(Image.open(f).convert('RGB'))
  diff=(a!=b).any(axis=2)
  assert not diff[23:48].any(),f
  assert not diff[167:].any(),f
  for y in range(48,167):
   if (y-50)%3:assert not diff[y].any(),(f,y)
   else:assert not b[y][diff[y]].any(),(f,y)
 print(side, len(files),'captures; only obsolete scanlines removed below header')

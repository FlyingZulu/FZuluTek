"""Export nearest-neighbour enlarged RGB565 host output. No re-rendering."""
from pathlib import Path
from PIL import Image
import numpy as np
p=Path(__file__).parent
raw=np.fromfile(p/'out/vu.rgb565',dtype='<u2').reshape(-1,23,240)
r=(raw>>11).astype(np.uint32);g=((raw>>5)&63).astype(np.uint32);b=(raw&31).astype(np.uint32)
ar=np.stack(((r*255+15)//31,(g*255+31)//63,(b*255+15)//31),axis=-1).astype('uint8')
ims=[Image.fromarray(row).resize((1200,115),Image.Resampling.NEAREST) for row in ar[::2]]
ims[0].save(p/'out/Zulu-Garage-VU-RGB565.gif',save_all=True,append_images=ims[1:],duration=55,loop=0,disposal=1)

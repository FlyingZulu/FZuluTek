from pathlib import Path
from PIL import Image,ImageChops,ImageOps
R=Path(__file__).parent
A=R/'assets'
def op(name):return Image.open(A/name)
a=op('Zulu-KIT-mini-20px-noir-sur-blanc.png').convert('L');b=op('Zulu-KIT-mini-20px-blanc-sur-noir.png').convert('L')
assert a.size==b.size==(20,20)
assert ImageChops.difference(ImageOps.invert(a),b).getbbox() is None
a=op('Zulu-POW-mini-20px-contour-noir.png');b=op('Zulu-POW-mini-20px-contour-blanc.png')
assert a.size==b.size==(20,20)
assert ImageChops.difference(a.getchannel('A'),b.getchannel('A')).getbbox() is None
assert ImageChops.difference(ImageOps.invert(a.convert('RGB')),b.convert('RGB')).getbbox() is None
assert a.getchannel('A').getbbox()[3]-a.getchannel('A').getbbox()[1]==16
print('PASS: native KIT/POW polarity, geometry and POW height 16 px')

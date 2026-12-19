from PIL import Image
import sys
im=Image.open(sys.argv[1]).convert('RGB');assert im.size==(1280,820)
def word(x,y):return sum(1<<b for b in range(32) if max(im.getpixel((370+2*(x+b)+1,42+2*y+1)))>180)
magic,seq,xrun,done=[word(x,1) for x in range(0,128,32)]
assert (magic,seq,done)==(0x52333644,36,1),(magic,seq,done)
print('type,blocks,max_us,max_vs_256frames_pct,pool_B,state_B,platform_xruns')
for j,t in enumerate(['phaser4','phaser6','ring']):
 c,m,s,p,st,ready,xr=[word(x,16+8*j+1) for x in range(0,224,32)]
 assert c==8 and ready==1,(t,c,ready)
 print(f'{t},{c},{m/24:.3f},{m/24/(256/44100*1e6)*100:.3f},{p},{st},{xr}')

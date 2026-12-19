"""Decode the intentionally machine-readable diagnostic LCD in fm1-live panel."""
import sys
from PIL import Image
im=Image.open(sys.argv[1]).convert('RGB')
# Official 1280x820 FM1 panel, LCD 240x240 at (370,42), scale 2.
assert im.size==(1280,820)
def word(x,y):return sum(1<<b for b in range(32) if max(im.getpixel((370+2*(x+b)+1,42+2*y+1)))>180)
magic,seq,xrun,done=[word(x,1) for x in range(0,128,32)]
eligible=len(sys.argv)>2 and sys.argv[2]=="eligible"
assert magic==0x52333444 and seq==(96 if eligible else 312) and done==1
types=['od','rat','fuzz','mojo','chorus','flanger','trem','pan','bbd','tempo','ping','plate','black','gate','shim0','shimA','shimB','deci','crush','tape','retour','feed','matiere','multi','espace','pulse']
if eligible:types=['rat','fuzz','tempo','plate','black','retour','espace','pulse']
frames=256 if eligible else 32
print(f'# completed callbacks={seq}, platform_xruns={xrun}, done={done}; {frames} wet frames within 256-frame callback, 44100 @ 240 MHz model')
print('type,blocks,max_ticks24,avg_ticks24,pool_B,state_B,ready,platform_xruns,max_us,max_vs_measured_frame_deadline_pct')
for j,t in enumerate(types):
 c,m,s,p,st,ready,xr=[word(x,16+8*j+1) for x in range(0,224,32)]
 assert c==8 and ready==1,(t,c,ready)
 print(f'{t},{c},{m},{s/c:.3f},{p},{st},{ready},{xr},{m/24:.3f},{m/24/(frames/44100*1e6)*100:.3f}')

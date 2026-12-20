import sys
from PIL import Image
im=Image.open(sys.argv[1]).convert('RGB');assert im.size==(1280,820)
def word(x,y):return sum(1<<b for b in range(32) if max(im.getpixel((370+2*(x+b)+1,42+2*y+1)))>180)
magic,seq,xrun,done=[word(x,1) for x in range(0,128,32)]
assert (magic,seq,done)==(0x52333944,156,1),(magic,seq,done)
print(f'# callbacks={seq} platform_xruns={xrun}, done={done}, 256 frames 44100Hz, model 240MHz')
print('case,blocks,max_us,avg_us,pct_256_period,pool_B,state_B,platform_xruns')
for j,t in enumerate(['dry_scope','ring180','multi_comp','crush_float_refused','deci_float_refused','feed_float_refused','matiere_comp_refused','pulse','chain3_candidates','chain7_exploratory_NON_ADMISSIBLE','multi_mode1','feed_max_pool','pulse_mode1']):
 c,m,s,p,st,ready,xr=[word(x,16+8*j+1) for x in range(0,224,32)]
 assert c==8 and ready==1,(t,c,ready)
 print(f'{t},{c},{m/24:.3f},{s/c/24:.3f},{m/24/(256/44100*1e6)*100:.3f},{p},{st},{xr}')

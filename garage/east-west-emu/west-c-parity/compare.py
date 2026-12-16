import pathlib,sys,struct,math
java=pathlib.Path(sys.argv[1]).read_bytes(); c=pathlib.Path(sys.argv[2]).read_bytes()
assert len(java)==len(c)==12*240*256*2
names=['Fold','Modal','FM','Grain','Fold PCM direct','Modal PCM','FM carrier + mod PCM direct','FM mod Grain reverse','FM East input','Grain reverse','PCM direct reverse','Switch + Drone']
for i,name in enumerate(names):
 n=240*256; offset=i*n*2; a=struct.unpack_from(f'<{n}h',java,offset); b=struct.unpack_from(f'<{n}h',c,offset); diff=[x-y for x,y in zip(a,b)]; peak=max(map(abs,diff)); rms=math.sqrt(sum(x*x for x in diff)/n); ref=math.sqrt(sum(x*x for x in a)/n); equal=sum(x==0 for x in diff)/n*100
 print(f'{name:29s} peak error {peak:5d} LSB | rms {rms:.5f} | match {equal:.4f}% | ref rms {ref:.2f}')
 assert ref>1 and peak<=1, f'{name} exceeds strict 1 LSB comparison'

"""Independent frame-count and sample comparison of raw stage packets."""
import pathlib,sys,hashlib,math,struct
import numpy as np
p=pathlib.Path(sys.argv[1]);fs=[open(p/f'{x}.raw','rb') for x in ('m0','m1','m2','san')]
hashes=[hashlib.sha256() for _ in range(3)];n0=0;peaks=[0]*3;nonzero=[0]*3;mixpeak=[0.0]*4
for b in range(10336):
 # Input samples needed for output indices [b*256 .. (b+1)*256-1]
 end=1+(((b+1)*256-1)*136)//125;n=end-n0;n0=end
 data=[f.read(n*6+256*8) for f in fs];assert all(len(x)==n*6+256*8 for x in data)
 assert all(data[0][:6*n]==x[:6*n] for x in data[1:]);assert data[1]==data[2]==data[3]
 for j in range(3):
  v=data[0][j*n*2:(j+1)*n*2];hashes[j].update(v);a=np.frombuffer(v,dtype='<i2').astype('int32')
  peaks[j]=max(peaks[j],int(np.max(np.abs(a))));nonzero[j]+=int(np.count_nonzero(a))
 for i,x in enumerate(data):
  a=np.frombuffer(x[6*n:],dtype='<f4');assert np.all(np.isfinite(a));mixpeak[i]=max(mixpeak[i],float(np.max(np.abs(a))))
assert all(not f.read(1) for f in fs)
assert all(nonzero);assert all(x<32767 for x in peaks)
print('West frames/lane',n0,'exact inter-profile samples',3*n0,'output stereo frames',10336*256,'chain/GLO/SAN entire packets byte identical')
for i,h in enumerate(hashes):print('lane',i,'SHA256',h.hexdigest(),'peak',peaks[i],'nonzero',nonzero[i])
print('max abs mix per profile',mixpeak)

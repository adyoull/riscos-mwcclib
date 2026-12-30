# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# <fenv.h> flags after each call in two of peer's files: cmpflags.py FPA OURS NAMES [examples]
import numpy as np,struct,sys
r=lambda f:np.fromfile(f,'<u4').reshape(-1,10)
a,b=r(sys.argv[1]),r(sys.argv[2]); n=[l.strip() for l in open(sys.argv[3])]; show=int(sys.argv[4]) if len(sys.argv)>4 else 0
fd=lambda h,l:struct.unpack('>d',struct.pack('>II',int(h),int(l)))[0]
a_=(a[:,:5]==b[:,:5]).all(1); a,b=a[a_],b[a_]	# (the test's own sums can differ in a NaN)
B={1:'IV',2:'DZ',4:'OF',8:'UF',16:'IX'}; tot=0
for i,m in enumerate(n):
    k=a[:,0]==i; x,y=a[k],b[k]; o=[]
    for bit,l in B.items():
        lo=((x[:,8]&bit)>0)&((y[:,8]&bit)==0); mo=((x[:,8]&bit)==0)&((y[:,8]&bit)>0); tot+=lo.sum()+mo.sum()
        for z,w in((lo,'missing'),(mo,'extra')):
            if z.any(): o.append(f'{l} {w} {z.sum()}'+''.join(' (%.9g,%.9g)=%.9g e%d'%(fd(*x[j,1:3]),fd(*x[j,3:5]),fd(*x[j,5:7]),x[j,7]) for j in np.nonzero(z)[0][:show]))
    if o: print('%-10s of %d: '%(m,k.sum())+'; '.join(o))
print('total',tot)

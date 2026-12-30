# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
import sys,struct,re,collections
rd=lambda v:open(D+v,encoding='latin-1').read().split('\n')[:-1]
D=sys.argv[1]; a=rd(sys.argv[2]); b=rd(sys.argv[3]); show=int(sys.argv[4])
fd=lambda h:struct.unpack('>d',bytes.fromhex(h))[0]
def ulp(x,y):
    f=lambda z:(z if z<1<<63 else (1<<63)-z); return abs(f(int(x,16))-f(int(y,16)))
C=collections.Counter(); F=collections.defaultdict(lambda:[0,0,0,None]); print(len(a),len(b))
kinds=collections.Counter()
for x,y in zip(a,b):
    n=x.split()[0]; F[n][0]+=1
    if x==y: C['same']+=1; continue
    xa,xr=x.split(' = 'if ' = ' in x else ' =',1); ya,yr=y.split(' = ' if ' = ' in y else ' =',1)
    if xa!=ya: C['ARGS DIFFER']+=1; F[n][3]=F[n][3] or (x,y); continue
    p=re.findall(r'R([0-9a-f]{16})',xr); q=re.findall(r'R([0-9a-f]{16})',yr)
    if re.sub(r'R[0-9a-f]{16}','R',xr)==re.sub(r'R[0-9a-f]{16}','R',yr):
        m=max(ulp(s,t) for s,t in zip(p,q)); rel=max((abs(fd(s)-fd(t))/max(abs(fd(s)),abs(fd(t)),1e-300) for s,t in zip(p,q) if s!=t),default=0)
        k='<=4 ulp' if m<=4 else '<1e-12' if rel<1e-12 else '<1e-9' if rel<1e-9 else 'more'
        C[k]+=1; F[n][1]=max(F[n][1],rel)
        if k in('more',): kinds[n]+=1; F[n][3]=F[n][3] or (x,y)
    else: C['kind']+=1; F[n][2]+=1; F[n][3]=F[n][3] or (x,y)
print(dict(C))
dec=lambda s:re.sub(r'R([0-9a-f]{16})',lambda m:'%.17g'%fd(m[1]),s)
for n,(t,r,k,e) in F.items():
    if e: print(f'{n} of {t}: kind {k}, worst rel {r:.2g}\n    ',dec(e[0])[:show],'\n    ',dec(e[1]).split(' =')[-1][:show])

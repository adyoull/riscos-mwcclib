# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
import struct,sys,collections,math,mpmath as mp
mp.mp.dps=60
R=sys.argv[1].rstrip('/')+'/'		# where cxtest's output files are
def d(h): return struct.unpack('>d' if len(h)==16 else '>f',bytes.fromhex(h))[0]
def load(f):
    o=collections.OrderedDict(); I={}
    for l in open(R+f):
        p=l.split()
        if p[0]=='in': I[int(p[1])]=[d(x) for x in p[2:]]
        else: o[p[0],int(p[1])]=p[2:]
    return I,o
def tru(n,a):
    x=mp.mpc(a[0],a[1]); y=mp.mpc(a[2],a[3]); r=mp.mpf(a[2]); I=mp.mpc(0,1)
    if n.endswith('F') : pass
    f={'cacos':mp.acos,'casin':mp.asin,'catan':mp.atan,'ccos':mp.cos,'csin':mp.sin,'ctan':mp.tan,'cacosh':mp.acosh,'casinh':mp.asinh,'catanh':mp.atanh,'ccosh':mp.cosh,'csinh':mp.sinh,'ctanh':mp.tanh,'cexp':mp.exp,'clog':mp.log,'csqrt':mp.sqrt,'conj':mp.conj,'cabs':abs,'carg':mp.arg,'creal':mp.re,'cimag':mp.im,'cproj':lambda z:z}
    if n in f: return f[n](x)
    g={'add':lambda:x+y,'sub':lambda:x-y,'mul':lambda:x*y,'div':lambda:x/y,'addr':lambda:x+r,'rsbr':lambda:r-x,'mulr':lambda:x*r,'divr':lambda:x/r,'rdiv':lambda:r/x,'muli':lambda:x*(I*r),'divi':lambda:x/(I*r),'addi':lambda:x+I*r,'subi':lambda:x-I*r,'rsbi':lambda:I*r-x,'mul1i':lambda:x*I,'div1i':lambda:x/I,'negm':lambda:-x,'cis':lambda:mp.mpc(a[0],-a[2]),'cpow':lambda:mp.exp(y*mp.log(x))}
    return g[n]() if n in g else None
if __name__=='__main__':
    q=sys.argv[2] if len(sys.argv)>2 else ''
    I,A=load('A'+q); _,F=load('F'+q); _,P=load(('P' if __import__('os').path.exists(R+'P'+q) else 'F')+q)
    print(len(A),len(F),len(P),'same keys',list(A)==list(F)==list(P))
    st=collections.defaultdict(lambda:collections.Counter()); ex={}
    for k,a in A.items():
        n=k[0]; s=st[n]; f=F[k]; p=P[k]; s['n']+=1
        s['A=P']+=a==p; s['A=F']+=a==f; s['F=P']+=f==p
        if n in('eq','ner','eqi','true'): 
            if a!=p: ex.setdefault(n,(I[k[1]],a,p))
            continue
        s['Asig']+=a==['SIG']; s['Psig']+=p==['SIG']; s['sigdiff']+=(a==['SIG'])!=(p==['SIG'])
        if (a==['SIG'])!=(p==['SIG']): ex.setdefault(n+' sig',(I[k[1]],a,p))
        fl=n[-1] in 'fF' and n not in('conjf0',); b=n[:-1] if fl else n
        try:
            arg=I[k[1]]
            if fl: arg=[struct.unpack('f',struct.pack('f',v))[0] for v in arg]
            if any(math.isinf(v) or math.isnan(v) for v in arg): continue
            t=tru(b,arg)
        except Exception: continue
        if t is None: continue
        t=mp.mpc(t); m=abs(t)
        for nm,r in(('A',a),('F',f),('P',p)):
            if r==['SIG']: continue
            v=[d(x) for x in r]; v+= [0]*(2-len(v))
            if any(math.isinf(z) or math.isnan(z) for z in v): s[nm+'inf']+=1; continue
            e=abs(mp.mpc(*v)-t)/m if m else abs(mp.mpc(*v)); e=float(e)
            u=1e-13 if not fl else 1e-5
            if e>u: s[nm+'bad']+=1; ex.setdefault(n+' '+nm+'bad',(arg,v,str(mp.nstr(t,17)),e))
            s[nm+'max']=max(s[nm+'max'],e)
    for n,s in st.items(): print(f'{n:8}',s['n'],'A=P',s['A=P'],'F=P',s['F=P'],'sig A/P',s['Asig'],s['Psig'],'diff',s['sigdiff'],'bad A/F/P',s['Abad'],s['Fbad'],s['Pbad'],'inf',s['Ainf'],s['Finf'],s['Pinf'],'max %.1e %.1e %.1e'%(s['Amax'],s['Fmax'],s['Pmax']))
    for k,v in ex.items(): print(k,str(v)[:230])

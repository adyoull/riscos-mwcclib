#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# CLib's stubs, with new names for what MWCCLib supplies itself: stubs.py OBJECTS OUT [plain]
# OBJECTS: RISC_OSLib's cl_stub_r, cl_stub2_r ... k_stub3_r, mathl, assembled as its Makefile does it
#   (objasm -apcs 3/32bit/fpe3 -PD "DEFAULT_TEXT SETL {TRUE}"); they're then the same as those in the DDE's C:o.stubs.
# Makes s.mwcstub1, 3 ... 8. s.mwcstub2 is gen.py's (kernel entry chunk 4). plain: keep the names, for a check
import struct,sys,re
from names import FP
S,O=sys.argv[1:3]; plain=len(sys.argv)>3
def chunks(b):
    return {b[12+16*i:20+16*i]:b[o:o+s] for i in range(struct.unpack('<I',b[8:12])[0]) for o,s in [struct.unpack('<II',b[20+16*i:28+16*i])]}
def load(f):
    c=chunks(open(f,'rb').read()); H=c[b'OBJ_HEAD']; T=c[b'OBJ_STRT']; A=c[b'OBJ_AREA']; o=0; areas=[]
    nm=lambda a:T[a:T.index(b'\0',a)].decode('latin-1')
    sy=[(nm(a),at,v,nm(ar) if ar else '') for a,at,v,ar in struct.iter_unpack('<4I',c[b'OBJ_SYMT'])]
    for i in range(struct.unpack('<I',H[8:12])[0]):
        a,at,sz,rl,_=struct.unpack('<5I',H[24+20*i:44+20*i]); d=b'' if at&0x1000 else A[o:o+sz]; o+=len(d)
        areas.append((nm(a),at,sz,d,{x:y for x,y in struct.iter_unpack('<2I',A[o:o+8*rl])})); o+=8*rl
    return sy,areas,struct.unpack('<2I',H[16:24])
def new(n): return n if plain or n not in FP and n not in ('setjmp','longjmp') else '__clib_'+n	# (those two: s.mwcjmp)
CC='EQ NE CS CC MI PL VS VC HI LS GE LT GT LE'.split()+['']
# the copyright lines of the sources that the objects are from
AC='; Copyright (C) Acorn Computers Ltd., 1988.'; PA='; Copyright 2002 Pace Micro Technology plc'
OWN={'mwcstub1':['; Copyright 1996 Acorn Computers Ltd',AC],'mwcstub3':['; Copyright 2022 RISC OS Open Ltd'],'mwcstub4':[PA,AC],
     'mwcstub5':[PA,AC],'mwcstub6':[PA,AC],'mwcstub7':[PA,AC],'mwcstub8':['; Copyright 2003 Tematic Ltd']}
def make(src,out,what):
    sy,areas,entry=load(f'{S}/{src}'); used=set()
    L=OWN[out]+[f'; Made by make/stubs.py from RISC_OSLib\'s {what} (Apache licence: see LICENSE-RISC_OSLib). Do not edit.',
       '; Changed for MWCCLib by Andrew Youll, December 2026: the functions that MWCCLib has itself have new names',
       '; here (__clib_sin and so on), so that a program that calls sin gets MWCCLib\'s.']
    for n,at,v,ar in sy:			# (what they ask for keeps its name: sinl is a branch to MWCCLib's sin)
        if at&3==2: L.append(f'        IMPORT  |{n}|'+(', WEAK' if at&16 else ''))
    ab=[(n,at,v) for n,at,v,ar in sy if at&7==7]; L+=[f'        EXPORT  |{n}|\n|{n}| * &{v:X}' for n,at,v in ab]
    where={}; tgt=set()
    for n,at,v,ar in sy:
        if at&3==3 and not at&4: where.setdefault((ar,v),[]).append((n,at))
    def lab(a,o):
        if (a,o) in where: return '|%s|'%new(where[a,o][0][0])
        tgt.add((a,o)); return f'|{a}.{o:X}|'
    body=[]
    for ai,(a,at,sz,d,r) in enumerate(areas):
        B=[f'        AREA    |{a}|, '+('CODE, READONLY' if at&0x200 else 'DATA, READONLY' if at&0x2000 else 'DATA, NOINIT' if at&0x1000 else 'DATA')]
        if ai==0 and entry[0]: B.append(('ENTRY',entry))
        body.append((a,B,[]))
        for o in range(0,sz,4):
            if at&0x1000: body[-1][2].append((o,None)); continue
            w=struct.unpack('<I',d[o:o+4])[0]; f=r.get(o); t=f'        DCD     &{w:X}'
            if f is not None:
                sym=f>>27&1; k=f>>24&3; s=sy[f&0xFFFFFF][0] if sym else areas[f&0xFFFFFF][0]
                if f>>26&1:
                    x=(w&0xFFFFFF)-(w>>23&1)*0x1000000; x=x*4+8+o; assert k==3 and w>>25&7==5
                    m='B'+('L' if w>>24&1 else '')+CC[w>>28]
                    if sym: assert x==0,(src,o,x); t=f'        {m:8}|{s}|'
                    else: t=f'        {m:8}'+lab(s,x)
                else:
                    assert k==2; t=f'        DCD     |{s}|'+(f' + &{w:X}' if w else '') if sym or not w else '        DCD     '+(lab(s,w) if s!='Stub$$Data' else f'|{s}| + &{w:X}')
            elif a=='Stub$$Entries': t='        MOV     pc, #0' if w==0xE3A0F000 else '        %       4' if w==0 else t
            body[-1][2].append((o,t))
        body[-1][2].append((sz,None))
    for a,B,W in body:
        z=0
        for x in B:
            if isinstance(x,tuple): L+=['        ENTRY'] if entry[1]==0 else sys.exit('entry')
            else: L.append(x)
        nz=[]; 
        for o,t in W:
            nl=[f'        EXPORT  |{new(n)}|'+(' [FPREGARGS]' if at&0x200 else '')+f'\n|{new(n)}|' for n,at in where.get((a,o),[])]+([f'|{a}.{o:X}|'] if (a,o) in tgt else [])
            if t is None:
                if nl or o==areas[[q[0] for q in areas].index(a)][2]:
                    if o>z: L.append(f'        %       {o-z}')
                    z=o
                L+=nl
            else: L+=nl+[t]; z=o+4
    L.append('        END'); open(f'{O}/{out}','w').write('\n'.join(L).replace('\n','\n')+'\n')
for a in (('cl_stub_r','mwcstub1','clib.s.cl_stub'),('k_stub3_r','mwcstub3','kernel.s.k_stub3'),('cl_stub2_r','mwcstub4','clib.s.cl_stub2'),('cl_stub3_r','mwcstub5','clib.s.cl_stub3'),
          ('cl_stub4_r','mwcstub6','clib.s.cl_stub4'),('cl_stub5_r','mwcstub7','clib.s.cl_stub5'),('mathl','mwcstub8','s.mathl')): make(*a)

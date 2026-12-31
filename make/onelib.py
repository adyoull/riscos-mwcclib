#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# Puts the FPA routines beside the fast ones in one library. Run after buildx.py and fallbackx.py, whose
# output (build/xs) has the fast routines' names: onelib.py build/xs ../MWCCLib
# Each gets a name of its own (__mwf_), and s.mwxroute pairs the two. That file is linked only if the
# program was compiled with -DMWC_FPA; c.mwcinit then sends each routine to its FPA one.
import re,sys
from names import FP,C90
X,O=sys.argv[1:]
rd=lambda p: open(p,encoding='latin-1').read()
ex=lambda t: [n for n in re.findall(r'EXPORT\s+\|([^|]+)\|',t) if n not in FP and not n.startswith('__mwc_99_')]	# (not the plain names)
F='core misc soft fpa'.split(); fast=set()
for f in 'core misc trig exp spec dec'.split(): fast|=set(ex(rd(f'{O}/s/mwc{f}')))
own2={n for f in ('core','misc','dec') for n in ex(rd(f'{O}/s/mwc{f}'))}
new=lambda n: '__mwf_'+(n[6:] if n.startswith('__mwc_') else n)
own={n for f in F for n in ex(rd(f'{X}/mwx{f}'))}
c=rd(f'{O}/c/mwxmath')			# (the C ones)
inc={n[6:] for n in fast}
cn={'__mwc_'+m for m in re.findall(r'^(?:double|float|int) (\w+)\(',c,re.M) if not m.startswith('_') and '__mwc_'+m in fast}
assert not cn&own,cn&own
allx=own|cn
miss={n for n in fast if n not in allx}; assert not miss,miss
for f in F+['fcore','fmisc']:
    t=rd(f'{X}/mwx{f}')
    t=re.sub(r'\|([^|\n]+)\|',lambda m: '|%s|'%(new(m[1]) if m[1] in own else m[1].replace('__mwc_old_','__mwc_xold_').replace('MWC$$Old','MWC$$XOld')),t)
    t=t.replace('make/build.py','make/buildx.py and onelib.py').replace('make/fallback.py','make/fallbackx.py and onelib.py')
    open(f'{O}/s/mwx{f}','w').write(t)
r=sorted(fast)
s='''; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
; Made by make/onelib.py. Do not edit.
; Each routine and its FPA one. Only a program compiled with -DMWC_FPA asks for this (see h.mwcfpa), and
; c.mwcinit then puts a branch at the start of each. An odd number is where its address is, plus 1. WEAK: the program's own files
; decide if those are linked. Not for s.mwccore's, s.mwcmisc's and s.mwcdec's, which MWCCLib itself uses: the linker
; doesn't fetch one for a library file that wants it later.
        AREA    |MWC$$Route|, DATA, READONLY
        EXPORT  |__mwc_fpa_route|
|__mwc_fpa_route|
'''
C=sorted(cn)		# (the C ones: s.mwxcfn has their addresses, as the linker warns of a reference from here)
s+='        IMPORT  |__mwf_cfn|\n'
# (a C99 function not always linked: its name in s.mwctrig99 and so on, not plain sinf, which could be the program's own. The linker wouldn't fetch s.mwctrig for that
# file if this one had asked, weakly, for __mwc_sinf first)
late=lambda n: '__mwc_99_'+n[6:] if n not in own2 and n[6:] in FP and n[6:] not in C90 else n
for n,q in ((late(n),n) for n in r):
    s+=f'        IMPORT  |{n}|{"" if q in own2 else ", WEAK"}\n'+(f'        DCD     |{n}|, |__mwf_cfn| + {4*C.index(q)+1}\n' if q in cn else f'        IMPORT  |{new(q)}|\n        DCD     |{n}|, |{new(q)}|\n')
s+='        END\n'
open(f'{O}/s/mwxcfn','w').write('''; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
; Made by make/onelib.py. Do not edit.
; Where the routines in c.mwxmath are, for s.mwxroute. Assembled with /softfp, as they're compiled.
        AREA    |MWC$$Cfn|, DATA, READONLY
        EXPORT  |__mwf_cfn|
|__mwf_cfn|
'''+''.join(f'        IMPORT  |{new(n)}|\n        DCD     |{new(n)}|\n' for n in C)+'        END\n')
for f in 'remainder','remainderf': s=s.replace(f'|__mwf_{f}|',f'|__mwo_{f}|')
for f in 'fmod','fmodf': s=s.replace(f'        DCD     |__mwc_{f}|, |__mwf_cfn| + {4*C.index("__mwc_"+f)+1}\n',f'        IMPORT  |__mwo_{f}|\n        DCD     |__mwc_{f}|, |__mwo_{f}|\n')
open(f'{O}/s/mwxroute','w').write(s)
ops='_f2d _d2f floor ceil trunc rint floorf ceilf truncf rintf fabsf sinf atanf sqrt sin cos tan asin acos atan exp log log10 pow sqrtf cosf tanf asinf acosf expf logf log10f powf _fmul _fdiv _frdiv _fadd _fsub _frsb _feq _fneq _fgr _fgeq _fls _fleq _fneg _dmul _ddiv _drdiv _dadd _dsub _drsb _deq _dneq _dgr _dgeq _dls _dleq _dneg'.split()
t='''; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
; Made by make/onelib.py. Do not edit.
; fmod, remainder and their float forms with -DMWC_FPA. If the first number is a subnormal, __mwf_odd (make/g_miscx.c)
; looks at what the program does next with the answer, as FPEmulator's depends on it.
        AREA    |C$$code$$MWCCLib|, CODE, READONLY
        IMPORT  |__mwf_odd|
'''
for f,d in ('fmod',1),('fmodf',0),('remainder',1),('remainderf',0):
    c=f in('fmod','fmodf'); w=f'__mwo_{f}_at' if c else f'__mwf_{f}'
    t+=f'''        EXPORT  |__mwo_{f}|
        IMPORT  |{w}|
|__mwo_{f}|
        MOV     ip, r0, LSL #1
        MOV{"S" if d else " "}    ip, ip, LSR #21
'''+('' if d else '        CMP     ip, #&380\n')+f'''        {"BEQ" if d else "BLS"}     %FT1
        LDR     ip, %FT2
'''+('        LDR     pc, [ip]\n' if c else '        MOV     pc, ip\n')+f'''1       SUB     sp, sp, #8
        MOV     ip, #{d}
        STR     ip, [sp, #4]
        STMFD   sp!, {{r0-r4, lr}}
        LDR     ip, %FT2
        MOV     lr, pc
'''+('        LDR     pc, [ip]\n' if c else '        MOV     pc, ip\n')+f'''        MOV     r2, r1
        MOV     r1, r0
        MOV     r0, sp
        ADR     r3, |__mwo_ops|
        BL      |__mwf_odd|
        LDMFD   sp!, {{r0-r4, lr}}
        ADD     sp, sp, #8
        MOV     pc, lr
2       DCD     |{w}|
'''
t+='|__mwo_ops|\n'+''.join(f'        IMPORT  |{o}|{"" if o[0]=="_" else ", WEAK"}\n        DCD     |{o}|\n' for o in ops)+'        DCD     1\n        END\n'
open(f'{O}/s/mwxodd','w').write(t)
p=f'{O}/s/mwxcfn'; t=open(p).read()
t=t.replace('        END\n',''.join(f'        IMPORT  |__mwf_{f}|\n        EXPORT  |__mwo_{f}_at|\n|__mwo_{f}_at|\n        DCD     |__mwf_{f}|\n' for f in('fmod','fmodf'))+'        END\n')
open(p,'w').write(t)
h='''/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* Made by make/onelib.py. Do not edit. */
/* The FPA routines' own names, for c.mwxmath and c.mwcfpe (before <math.h>, which uses these) */
'''+''.join(f'#define {n} {new(n)}\n'+(f'#define {n[6:]} {new(n)}\n' if n[6:] in FP and n[6:] != '__fpclassifyf' else '') for n in sorted(allx) if n.startswith('__mwc_') and not re.match('__mwc_[st]_',n))
open(f'{O}/h/mwxnames','w').write(h)
print(len(r),'routed,',len(allx),'FPA names')

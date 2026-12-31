#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# (made from fallback.py, for MWC_FPA: s.mwxfcore, s.mwxfmisc. Run after buildx.py: fallbackx.py build/xs)
# s.mwcfcore, s.mwcfmisc...: what each routine becomes on a machine without the right VFP:
# whole-number sums, CLib's own functions (FPA) for the rest.
import sys
from names import FP
cl=lambda n: '__clib_'+n if n in FP else n		# (CLib's own: s.mwcstub1 ...)
O=sys.argv[1]
def pf(n): return n if n.startswith('_') and not n.startswith('__') or n.startswith('__mwc') else '__mwc_'+n
HEAD='''; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
; Made by make/fallback.py. Do not edit.
; For machines without VFPv3 (Iyonix, Risc PC, Pi 1): what s.mwx%s's routines become there:
; whole-number sums (s.mwxsoft), and CLib's own functions, which use FPA. A double is in a register pair as FPA has it in memory. The table at the end pairs each
; routine with the one here; c.mwcinit puts a branch at the start of each if they're needed.
        AREA    |C$$code$$MWCOld|, CODE, READONLY
'''
LDD='        STMFD   sp!, {r0, r1}\n        LDFD    f0, [sp], #8\n'
RD='        STFD    f0, [sp, #-8]!\n        LDMFD   sp!, {r0, r1}\n        MOV     pc, lr\n'
RS='        STFS    f0, [sp, #-4]!\n        LDR     r0, [sp], #4\n        MOV     pc, lr\n'
TWO32='        ADF%s   f0, f0, f1              ; + 2^32\n'
# the sums: whole-number routines (s.mwxsoft), as an FPA instruction on its own costs a trap
core={n:('B','__mwc_s'+n) for n in open('build/xcore.names').read().split()}
CLASS='''        MOVS    r2, r0, LSL #1          ; exponent and fraction, no sign
        ORREQS  r3, r1, r2
        MOVEQ   r0, #0                  ; zero
        MOVEQ   pc, lr
        MOV     r2, r0, LSL #1
        MOVS    r2, r2, LSR #21
        MOVEQ   r0, #1                  ; subnormal
        MOVEQ   pc, lr
        ADD     r2, r2, #1
        CMP     r2, #2048
        MOVLT   r0, #2                  ; normal
        MOVLT   pc, lr
        ORRS    r2, r1, r0, LSL #12
        MOVEQ   r0, #3                  ; infinite
        MOVNE   r0, #4                  ; not a number
        MOV     pc, lr
'''
CLASSF=LDD+'''        MVFS    f0, f0
        STFS    f0, [sp, #-4]!
        LDR     r0, [sp], #4
        MOVS    r2, r0, LSL #1
        MOVEQ   r0, #0
        MOVEQ   pc, lr
        CMP     r2, #&01000000
        MOVCC   r0, #1
        MOVCC   pc, lr
        CMP     r2, #&FF000000
        MOVCC   r0, #2
        MOVEQ   r0, #3
        MOVHI   r0, #4
        MOV     pc, lr
'''
def call(n,r): # CLib's own: its answer is in f0
    return f'        STR     lr, [sp, #-4]!\n        BL      |{cl(n)}|\n'+('        STFD    f0, [sp, #-8]!\n        LDMFD   sp!, {r0, r1, pc}\n' if r=='d' else '        STFS    f0, [sp, #-4]!\n        LDMFD   sp!, {r0, pc}\n')
def call3(n,r): # the third double is on the stack
    return f'''        STMFD   sp!, {{r4, r5, lr}}
        ADD     r4, sp, #12
        LDMIA   r4, {{r4, r5}}
        STMFD   sp!, {{r4, r5}}
        BL      |{cl(n)}|
        ADD     sp, sp, #8
'''+('        STFD    f0, [sp, #-8]!\n        LDMFD   sp!, {r0, r1, r4, r5, pc}\n' if r=='d' else '        STFS    f0, [sp, #-4]!\n        LDMFD   sp!, {r0, r4, r5, pc}\n')
def calls(n,r): # its fifth word (remquo's pointer) is on the stack
    return f'''        LDR     ip, [sp]
        STR     lr, [sp, #-4]!
        STR     ip, [sp, #-4]!
        MOV     lr, #0                  ; CLib doesn't always set it
        STR     lr, [ip]
        BL      |{cl(n)}|
        ADD     sp, sp, #4
'''+('        STFD    f0, [sp, #-8]!\n        LDMFD   sp!, {r0, r1, pc}\n' if r=='d' else '        STFS    f0, [sp, #-4]!\n        LDMFD   sp!, {r0, pc}\n')
def math(names):
    d={}
    for n in names.split(): d[n]=call(n,'d'); d[n+'f']=call(n+'f','f')
    return d
misc=math('sqrt floor ceil trunc rint round nearbyint frexp modf ldexp scalbn logb fmod remquo remainder fmax fmin fdim hypot nextafter cbrt')
misc['remquo']=calls('remquo','d'); misc['remquof']=calls('remquof','f')
misc['nexttowardf']=call('nexttowardf','f'); misc['fma']=call3('fma','d'); misc['fmaf']=call3('fmaf','f')
for n in 'lrint lround llrint llround ilogb'.split(): misc[n]=('B',cl(n)); misc[n+'f']=('B',cl(n+'f'))
for n in 'fegetround','fesetround': misc[n]=('B',cl(n))
for n in 'feclearexcept fegetexceptflag fesetexceptflag feraiseexcept fetestexcept fegetenv feholdexcept fesetenv feupdateenv'.split(): misc[n]=('B','__mwc_e_'+n)	# (c.mwcfpe)
misc['fabs']='        BIC     r0, r0, #&80000000\n        MOV     pc, lr\n'
misc['fabsf']=LDD+'        ABSS    f0, f0\n'+RS
misc['copysign']='        BIC     r0, r0, #&80000000\n        AND     r2, r2, #&80000000\n        ORR     r0, r0, r2\n        MOV     pc, lr\n'
misc['copysignf']=LDD+'        MVFS    f0, f0\n        STFS    f0, [sp, #-4]!\n        LDR     r0, [sp], #4\n        BIC     r0, r0, #&80000000\n        AND     r2, r2, #&80000000\n        ORR     r0, r0, r2\n        MOV     pc, lr\n'
misc['__fpclassifyd']=CLASS; misc['__fpclassifyf']=CLASSF
misc['__signbitd']='        AND     r0, r0, #&80000000\n        MOV     pc, lr\n'
for n,c in(('isless','ls'),('islessequal','leq'),('isgreater','gr'),('isgreaterequal','geq')): misc[n]=('B','__mwc_s_d'+c)
for n in('islessgreater','isunordered'): misc[n]=('B','__mwc_s_'+n)
soft=set(open('build/xsoft.names').read().split())
core={n:('B','__mwc_t'+n if '__mwc_t'+n in soft else '__mwc_s'+n) for n in open('build/xcore.names').read().split()}
core['sqrt']=('B','__mwc_xsqrt'); core.pop('__mwc_sqrt',0); core['__mwc_fpnote']=('B','__mwc_s_fneg')	# (never called there)
keep=set(open('build/xmisc.names').read().split()); misc={n:t for n,t in misc.items() if pf(n) in keep}
for n in 'isless islessequal isgreater isgreaterequal islessgreater isunordered'.split(): misc[n]=('B','__mwc_t_'+n)
G=dict(core=core,misc=misc)
for g,t in G.items():
    want=set(open(f'build/x{g}.names').read().split())-{pf('odd')};	# (whole numbers only)
    have={pf(n) for n in t}
    assert want==have,(g,want^have)
    ext=set(); L=[]
    for n,c in t.items():
        if isinstance(c,tuple): ext.add(c[1])
        else:
            ext|={x.split('|')[1] for x in c.split('\n') if 'BL ' in x}; L.append(f'|o${n}|\n{c}')
    s=HEAD%g+''.join(f'        IMPORT  |{n}|\n' for n in sorted(ext))+'\n'.join(L)
    if not L: s=s[:s.index('        AREA')]+''.join(f'        IMPORT  |{n}|\n' for n in sorted(ext))
    s+=f'\n        AREA    |MWC$$Old|, DATA, READONLY\n        EXPORT  |__mwc_old_{g}|\n|__mwc_old_{g}|\n'
    s+=''.join(f'        IMPORT  |{pf(n)}|\n        DCD     |{pf(n)}|, '+(f'|{c[1]}|' if isinstance(c,tuple) else f'|o${n}|')+'\n' for n,c in t.items())
    open(f'{O}/mwxf{g}','w').write(s.replace('$$','$$')+'        END\n')
    print('mwxf'+g,len(t))

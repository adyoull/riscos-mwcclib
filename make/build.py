#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# g_*.c with musl's functions -> position-independent code -> ObjAsm source in MWCCLib/s
import subprocess as S,struct,sys,os,re
M=sys.argv[1]; OUT=sys.argv[2]; B='build'; os.makedirs(B,exist_ok=True)
CC='arm-linux-gnueabihf-gcc'
CF=('-std=c99 -D_XOPEN_SOURCE=700 -O2 -marm -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=softfp -ffp-contract=off -fno-builtin -ffreestanding -nostdinc -fPIC '
 '-fvisibility=hidden -mno-unaligned-access -ffunction-sections -fdata-sections -fstack-usage -fno-asynchronous-unwind-tables -fno-stack-protector -fexcess-precision=standard -frounding-math -ffixed-r10 -ffixed-r11 -w').split()
CF4=[x for x in CF if not x.startswith(('-march','-mfpu','-mfloat','-nostdinc','-mno-un'))]+['-march=armv4','-mfloat-abi=soft']
I=[f'-I{M}/{d}' for d in 'arch/arm arch/generic obj/include src/internal src/include include'.split()]
SKIP=re.compile(r'^(.*l|lgamma|lgammaf|nearbyintf?|signgam|j[01n]f?|fenv|sincosf?|significandf?|finitef?|scalbf?)\.c$'); KEEP={'ceil.c','floor.c'}
KEEP|={'__rem_pio2_large.c','ceil.c'}
# the plain names (sin) beside ours (__mwc_sin), at the same place
from names import MATH,FENV,CLASS,C90
ALSO={'__mwc_copysign':['copysign','__copysignd'],'__mwc_nextafter':['nextafter','nexttoward'],'__mwc_nexttowardf':['nexttowardf']}
# C90's are here with ours. C99's (round, fmin ...) are in files of their own, s.mwcmisc99 ..., so that a program
# with a round of its own links, as it does with C:o.stubs
def plain(t,g):
    late=[]
    def f(m):
        n=m[1]; q=ALSO.get(n) or ([n[6:]] if n.startswith('__mwc_') and n[6:] in MATH+FENV+['__fpclassifyd','__signbitd'] else [])
        late.extend((x,n) for x in q if x not in C90)
        return m[0]+''.join(f'        EXPORT  |{x}|\n|{x}|\n' for x in q if x in C90)
    t=re.sub(r'^\|([^|]+)\|\n',f,t,flags=re.M)
    if late:
        L=['; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).',f'; Made by make/build.py. Do not edit. C99\'s names for the routines in s.mwc{g}','        AREA    |C$$code$$MWCCLib|, CODE, READONLY, ALIGN=3']
        for x,n in late: L+=[f'        IMPORT  |{n}|',f'        EXPORT  |{x}|',f'        EXPORT  |__mwc_99_{x}|',f'|{x}|',f'|__mwc_99_{x}|',f'        B       |{n}|']
        open(f'{OUT}/mwc{g}99','w').write('\n'.join(L+['        END'])+'\n')
    return t
objs=[]
def run(c):
    r=S.run(c,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(c)+'\n'+r.stderr)
    return r.stdout
src=[f for f in sorted(os.listdir(M+'/src/math')) if f.endswith('.c') and (f in KEEP or not re.match(r'^(.*l|lgammaf?|nearbyintf?|signgam|j[01n]f?|sincosf?|significandf?|finitef?|scalbf?)\.c$',f))]
src=[f for f in src if not f.startswith('sqrt')]
run([CC,*CF,*I,'-c','sqrt.c','-o',f'{B}/m_sqrt.o']); objs.append(f'{B}/m_sqrt.o')
for f in src:
    o=f'{B}/m_{f[:-2]}.o'; run([CC,*CF,'-fno-strict-aliasing',*I,'-c',f'{M}/src/math/{f}','-o',o]); objs.append(o)
open(f'{B}/imp.s','w').write('\t.arch armv7-a\n\t.arm\n\t.section .text.imp,"ax"\n\t.global imp___mwc_matherr\n\t.hidden imp___mwc_matherr\n\t.type imp___mwc_matherr,%function\nimp___mwc_matherr:\t.word 0xE7F000F0\n')
run([CC,'-c',f'{B}/imp.s','-o',f'{B}/imp.o'])
LD='''SECTIONS { . = BASE; .text : { *(.text.X_*) *(.text*) . = ALIGN(8); *(.rodata*) . = ALIGN(4); }
 .bad : { *(.data*) *(.bss*) *(COMMON) *(.got*) } /DISCARD/ : { *(.ARM*) *(.comment) *(.note*) *(.dyn*) *(.hash) *(.gnu*) } }'''
AR=f'{B}/musl.a'; os.path.exists(AR) and os.remove(AR); run(['arm-linux-gnueabihf-ar','rcs',AR,*objs])
LG=run(['arm-linux-gnueabi-gcc','-print-libgcc-file-name']).strip()	# the ARM (not Thumb), integer one
STK={}	# exports that need more than the usual stack: checked on entry
SO=[]
for f in sorted(os.listdir('softfp')):
    if f.endswith('.c') and f not in('fp_mode.c','comparedf2.c','comparesf2.c'): run(['arm-linux-gnueabi-gcc',*[x for x in CF4 if x!='-std=c99'],'-std=gnu99','-Isoftfp','-c','softfp/'+f,'-o',f'{B}/s_{f[:-2]}.o']); SO.append(f'{B}/s_{f[:-2]}.o')
open(f'{B}/fpmode.c','w').write('int __fe_getround(void){return 0;} int __fe_raise_inexact(void){return 0;}\n')
run(['arm-linux-gnueabi-gcc',*CF4,'-c',f'{B}/fpmode.c','-o',f'{B}/s_mode.o']); SO.append(f'{B}/s_mode.o')
for g in 'core misc trig exp spec dec soft'.split():
    go=f'{B}/g_{g}.o'; bins=[]
    run(['arm-linux-gnueabi-gcc',*CF4,'-c',f'g_{g}.c','-o',go] if g in('dec','soft') else [CC,*CF,*I,'-c',f'g_{g}.c','-o',go])
    if g=='core': run([CC,'-c','core.s','-o',f'{B}/core_s.o']); run(['arm-linux-gnueabihf-ld','-r',go,f'{B}/core_s.o','-o',f'{B}/core_r.o']); go=f'{B}/core_r.o'
    ex=re.findall(r' [Tt] (X_\S+)',run(['arm-linux-gnueabihf-nm','--defined-only',go]))
    for base in (0,0x5A3000):
        open(f'{B}/l.ld','w').write(LD.replace('BASE',hex(base))); e=f'{B}/{g}_{base:x}.elf'
        lg=run(['arm-linux-gnueabi-gcc' if g in('dec','soft') else CC,'-nostdlib','-static','-Wl,--gc-sections,--no-warn-rwx-segments','-Wl,-T,'+f'{B}/l.ld',*['-Wl,-u,'+x for x in ex],'-Wl,-e,'+ex[0],'-Wl,--undefined='+ex[0],go,*([] if g=='dec' else SO if g=='soft' else [f'{B}/imp.o',AR,LG]),'-o',e])
        run(['arm-linux-gnueabihf-objcopy','-O','binary','-j','.text',e,e+'.bin']); bins.append(open(e+'.bin','rb').read())
    if bins[0]!=bins[1]: sys.exit(g+': not position independent')
    sec=run(['arm-linux-gnueabihf-size','-A',f'{B}/{g}_0.elf'])
    m=re.search(r'\.bad\s+(\d+)',sec)
    if m and int(m[1]): sys.exit(g+': has writable data\n'+sec)
    sy={}
    for l in run(['arm-linux-gnueabihf-nm',f'{B}/{g}_0.elf']).splitlines():
        a,t,n=l.split(); 
        if t in 'tT': sy[n]=int(a,16)
    b=bins[0]; b+=b'\0'*(-len(b)%4); w=struct.unpack('<%dI'%(len(b)//4),b)
    big=g in('trig','spec','dec')
    lab={}; imp={}
    for n,a in sy.items():
        if n.startswith('X_'): lab.setdefault(a,[]).append(n[2:])
        if n.startswith('imp_'): imp[a]=n[4:]
    pf=lambda n: n if n.startswith('_') and not n.startswith('__') or n.startswith('__mwc') else '__mwc_'+n
    L=['; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).',f'; Made by make/build.py from make/g_{g}.c'+('' if g in('core','dec') else ' and LLVM\'s soft floating point (Apache 2.0 with LLVM exceptions, see LICENSE-LLVM)' if g=='soft' else ' and musl\'s maths functions (MIT, see LICENSE-musl)')+(', with __aeabi_l2d and __adddf3 from GCC\'s libgcc (see LICENSE-libgcc)' if g=='misc' else '')+'. Do not edit.',
       "        AREA    |C$$code$$MWCCLib|, CODE, READONLY, ALIGN=3",'        ARM']
    names=sorted(pf(n) for v in lab.values() for n in v); L+=[f'        EXPORT  |{n}|' for n in names]; L+=[f'        IMPORT  |{n}|' for n in sorted(set(imp.values()))]
    if big: L+=['        IMPORT  |__rt_stkovf_split_big|']
    L+=['        IMPORT  |__mwc_ctor|','base']; i=0; run_=[]
    def flush():
        global run_
        if run_: L.append('        DCD     '+','.join('&%X'%x for x in run_)); run_=[]
    for i,x in enumerate(w):
        a=4*i
        if a in lab:
            flush()
            for n in lab[a]: L.append(('i.' if 0 else '')+(f'|{pf(n)}|' if not big else f'|b$${n}|'))
        if a in imp: flush(); L.append(f'        B       |{imp[a]}|'); continue
        run_.append(x)
        if len(run_)==8: flush()
    flush()
    if g not in('dec','soft'): L+=[f'        IMPORT  |__mwc_old_{g}|',f'        DCD     |__mwc_old_{g}|         ; (its FPA counterparts, for machines without VFP)']
    if g=='core': L+=['        IMPORT  |_ll_add|','        DCD     |_ll_add|             ; (from s.mwcstub2, before C:o.stubs has one)']
    if big:
        L.append('; a check for enough stack first, as the compiler does')
        need={'trig':1024,'spec':1536,'dec':2560}[g]
        for v in lab.values():
            for n in v:
                L+=[f'|{pf(n)}|','        MOV     ip, sp','        STMDB   sp!, {fp, ip, lr, pc}','        SUB     fp, ip, #4',f'        SUB     ip, sp, #{need}','        CMP     ip, sl','        BLMI    |__rt_stkovf_split_big|',f'        BL      |b$${n}|','        LDMDB   fp, {fp, sp, pc}']
    L+=['        DCD     |__mwc_ctor|          ; (so that it is linked)','        END']; open(f'{OUT}/mwc{g}','w').write(plain('\n'.join(L)+'\n',g))
    open(f'{B}/{g}.names','w').write('\n'.join(names))
    print(g,len(b),'bytes,',len(names),'entries')

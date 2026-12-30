#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# (made from build.py: the modules of MWC_FPA. Its output goes to build/xs, for fallbackx.py and onelib.py)
# g_*x.c with musl's functions -> position-independent code -> ObjAsm source
import subprocess as S,struct,sys,os,re
M=sys.argv[1]; OUT=sys.argv[2]; B='build'; os.makedirs(B,exist_ok=True)
CC='arm-linux-gnueabihf-gcc'
CF=('-std=c99 -D_XOPEN_SOURCE=700 -O2 -marm -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=softfp -ffp-contract=off -fno-builtin -ffreestanding -nostdinc -fPIC '
 '-fvisibility=hidden -mno-unaligned-access -ffunction-sections -fdata-sections -fstack-usage -fno-asynchronous-unwind-tables -fno-stack-protector -fexcess-precision=standard -frounding-math -ffixed-r10 -ffixed-r11 -w').split()
CF4=[x for x in CF if not x.startswith(('-march','-mfpu','-mfloat','-nostdinc','-mno-un'))]+['-march=armv4','-mfloat-abi=soft']
I=[f'-I{M}/{d}' for d in 'arch/arm arch/generic obj/include src/internal src/include include'.split()]
SKIP=re.compile(r'^(.*l|lgamma|lgammaf|nearbyintf?|signgam|j[01n]f?|fenv|sincosf?|significandf?|finitef?|scalbf?)\.c$'); KEEP={'ceil.c','floor.c'}
KEEP|={'__rem_pio2_large.c','ceil.c'}
objs=[]
FPA_FROM=["; Parts are from RISC_OSLib's clib.s.cl_body and s.mathasm: Copyright 1996 Acorn Computers Ltd,", '; Copyright (C) Acorn Computers Ltd., 1988, Copyright 2004 Castle Technology Ltd. Apache licence 2.0,',
  '; see LICENSE-RISC_OSLib. Changed for MWCCLib by Andrew Youll, December 2026.',
  '; FPEmulator: Copyright (C) Advanced RISC Machines Limited, 1992-7 (now named ARM Limited).']
def run(c):
    r=S.run(c,capture_output=True,text=True)
    if r.returncode: sys.exit(' '.join(c)+'\n'+r.stderr)
    return r.stdout
src=[f for f in sorted(os.listdir(M+'/src/math')) if f.endswith('.c') and (f in KEEP or not re.match(r'^(.*l|lgammaf?|nearbyintf?|signgam|j[01n]f?|sincosf?|significandf?|finitef?|scalbf?)\.c$',f))]
src=[f for f in src if not f.startswith('sqrt')]
run([CC,*CF,*I,'-c','sqrt.c','-o',f'{B}/m_sqrt.o']); objs.append(f'{B}/m_sqrt.o')
for f in src:
    o=f'{B}/m_{f[:-2]}.o'; run([CC,*CF,'-fno-strict-aliasing',*I,'-c',f'{M}/src/math/{f}','-o',o]); objs.append(o)
IMP='__mwc_matherr __mwc_fpraise __mwc_seterr __mwc_slowd __mwc_slowf __mwc_slowc __mwc_slowcf __mwc_slowi __mwc_slowif __mwc_slowll __mwc_xsqrt __mwc_sfnote __mwc_sfget'.split()
open(f'{B}/imp.s','w').write('\t.arch armv4\n\t.arm\n'+''.join(f'\t.section .text.imp_{n},"ax"\n\t.global imp_{n}\n\t.hidden imp_{n}\n\t.type imp_{n},%function\nimp_{n}:\t.word 0xE7F000F0\n' for n in IMP))
run([CC,'-c',f'{B}/imp.s','-o',f'{B}/imp.o']); run(['arm-linux-gnueabi-gcc','-c',f'{B}/imp.s','-o',f'{B}/imp4.o'])
LD='''SECTIONS { . = BASE; .text : { *(.text.X_*) *(.text*) . = ALIGN(8); *(.rodata*) . = ALIGN(4); }
 .bad : { *(.data*) *(.bss*) *(COMMON) *(.got*) } /DISCARD/ : { *(.ARM*) *(.comment) *(.note*) *(.dyn*) *(.hash) *(.gnu*) } }'''
AR=f'{B}/musl.a'; os.path.exists(AR) and os.remove(AR); run(['arm-linux-gnueabihf-ar','rcs',AR,*objs])
LG=run(['arm-linux-gnueabi-gcc','-print-libgcc-file-name']).strip()	# the ARM (not Thumb), integer one
STK={}	# exports that need more than the usual stack: checked on entry
SO=[]
for f in sorted(os.listdir('softfp')):
    if f.endswith('.c') and f not in('fp_mode.c','comparedf2.c','comparesf2.c'): run(['arm-linux-gnueabi-gcc',*[x for x in CF4 if x!='-std=c99'],'-std=gnu99','-Isoftfp','-c','softfp/'+f,'-o',f'{B}/s_{f[:-2]}.o']); SO.append(f'{B}/s_{f[:-2]}.o')
open(f'{B}/fpmode.c','w').write('extern void imp___mwc_sfnote (int) __attribute__ ((visibility ("hidden"))); int __fe_getround(void){return 0;} int __fe_raise_inexact(void){imp___mwc_sfnote (16); return 0;}\n')
run(['arm-linux-gnueabi-gcc',*CF4,'-c',f'{B}/fpmode.c','-o',f'{B}/sx_mode.o']); SO.append(f'{B}/sx_mode.o')
OUTN=dict(core='mwxcore',misc='mwxmisc',soft='mwxsoft',fpa='mwxfpa')
for g in 'core misc soft fpa'.split():
    gs=g if g=='fpa' else g+'x'; g4=g in('soft','fpa')
    go=f'{B}/gx_{g}.o'; bins=[]
    run(['arm-linux-gnueabi-gcc',*[x for x in CF4 if x!='-std=c99'],'-std=gnu99','-c',f'g_{gs}.c','-o',go] if g4 else [CC,*CF,*I,'-c',f'g_{gs}.c','-o',go])
    if g=='core': run([CC,'-c','core_x.s','-o',f'{B}/core_s.o']); run(['arm-linux-gnueabihf-ld','-r',go,f'{B}/core_s.o','-o',f'{B}/core_r.o']); go=f'{B}/core_r.o'
    ex=re.findall(r' [Tt] (X_\S+)',run(['arm-linux-gnueabihf-nm','--defined-only',go]))
    for base in (0,0x5A3000):
        open(f'{B}/l.ld','w').write(LD.replace('BASE',hex(base))); e=f'{B}/x{g}_{base:x}.elf'
        lg=run(['arm-linux-gnueabi-gcc' if g4 else CC,'-nostdlib','-static','-Wl,--gc-sections,--no-warn-rwx-segments','-Wl,-T,'+f'{B}/l.ld',*['-Wl,-u,'+x for x in ex],'-Wl,-e,'+ex[0],'-Wl,--undefined='+ex[0],go,*([f'{B}/imp4.o',LG] if g=='fpa' else SO+[f'{B}/imp4.o'] if g=='soft' else [f'{B}/imp.o',AR,LG]),'-o',e])
        run(['arm-linux-gnueabihf-objcopy','-O','binary','-j','.text',e,e+'.bin']); bins.append(open(e+'.bin','rb').read())
    if bins[0]!=bins[1]: sys.exit(g+': not position independent')
    sec=run(['arm-linux-gnueabihf-size','-A',f'{B}/x{g}_0.elf'])
    m=re.search(r'\.bad\s+(\d+)',sec)
    if m and int(m[1]): sys.exit(g+': has writable data\n'+sec)
    sy={}
    for l in run(['arm-linux-gnueabihf-nm',f'{B}/x{g}_0.elf']).splitlines():
        a,t,n=l.split(); 
        if t in 'tT': sy[n]=int(a,16)
    b=bins[0]; b+=b'\0'*(-len(b)%4); w=struct.unpack('<%dI'%(len(b)//4),b)
    big=g=='fpa'
    lab={}; imp={}
    for n,a in sy.items():
        if n.startswith('X_'): lab.setdefault(a,[]).append(n[2:])
        if n.startswith('imp_'): imp[a]=n[4:]
    pf=lambda n: n if n.startswith('_') and not n.startswith('__') or n.startswith('__mwc') else '__mwc_'+n
    L=['; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).',*(FPA_FROM if g=='fpa' else []),f'; Made by make/build.py from make/g_{gs}.c'+('' if g=='core' else ' and make/trans.h, after FPEmulator (BSD licence, see LICENSE-FPEmulator)' if g=='fpa' else ' and LLVM\'s soft floating point (Apache 2.0 with LLVM exceptions, see LICENSE-LLVM)' if g=='soft' else ' and musl\'s maths functions (MIT, see LICENSE-musl)')+'. Do not edit.',
       "        AREA    |C$$code$$MWCCLib|, CODE, READONLY, ALIGN=3",'        ARM']
    slow=lambda n: n.startswith('__mwc_slow') and n not in('__mwc_slowd','__mwc_slowf')	# (arguments on the stack, and little stack used)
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
            for n in lab[a]: L.append(('i.' if 0 else '')+(f'|{pf(n)}|' if not big or slow(n) else f'|b$${n}|'))
        if a in imp: flush(); L.append(f'        B       |{imp[a]}|'); continue
        run_.append(x)
        if len(run_)==8: flush()
    flush()
    if not g4: L+=[f'        IMPORT  |__mwc_old_{g}|',f'        DCD     |__mwc_old_{g}|         ; (its FPA counterparts, for machines without VFP)']
    if g=='core': L+=['        IMPORT  |_ll_add|','        DCD     |_ll_add|             ; (from s.mwcstub2, before C:o.stubs has one)']
    if big:
        L.append('; a check for enough stack first, as the compiler does')
        need=1536
        for v in lab.values():
            for n in v:
                if slow(n): continue
                L+=[f'|{pf(n)}|','        MOV     ip, sp','        STMDB   sp!, {fp, ip, lr, pc}','        SUB     fp, ip, #4',f'        SUB     ip, sp, #{512 if "slow" in n else need}','        CMP     ip, sl','        BLMI    |__rt_stkovf_split_big|',*[x for o in range({'fma':2,'fmaf':2,'__mwc_slowd':3}.get(n,0),0,-1) for x in(f'        LDR     ip, [fp, #{4*o}]          ; what was on the stack','        STR     ip, [sp, #-4]!')],f'        BL      |b$${n}|','        LDMDB   fp, {fp, sp, pc}']
    L+=['        DCD     |__mwc_ctor|          ; (so that it is linked)','        END']; open(f'{OUT}/{OUTN[g]}','w').write('\n'.join(L)+'\n')
    open(f'{B}/x{g}.names','w').write('\n'.join(names))
    print(g,len(b),'bytes,',len(names),'entries')

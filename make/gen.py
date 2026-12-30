#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# RISC_OSLib's own sources -> MWCCLib's headers, printf, scanf and stub: gen.py RISC_OSLib-master ../MWCCLib
import sys,re
from names import *
R,O=sys.argv[1:]
rd=lambda p: open(f'{R}/{p}',encoding='latin1').read()
def wr(p,s): open(f'{O}/{p}','w',encoding='latin1').write(s)
NOTE='/* Changed for MWCCLib by Andrew Youll, December 2026: %s */\n'
HOOK='/* cc 5.97 mixes up neighbouring static const doubles with /softfp, unless this is off (define MWC_KEEP_CSE to\n   leave it on). It only helps from here on in a file: use -zpz0, after any -O, as well */\n#ifndef MWC_KEEP_CSE\n#pragma -z0\n#endif\n#ifdef MWC_FPA\n#include "mwcfpa.h"\n#endif\n'
def put(s,what,ins=''):	# after the header's own pragmas
    i=s.index('#pragma include_only_once\n')+len('#pragma include_only_once\n')
    return s[:i]+NOTE%what+'#ifdef __SOFTFP__\n'+HOOK+ins+'#endif\n'+s[i:]
# math.h
m=rd('clib/h/math')
m=put(m,'with -apcs /softfp, HUGE_VAL is MWCCLib\'s, and nothing is done with an FPA instruction','extern const double __mwc_huge_val;	/* infinity; with MWC_FPA, DBL_MAX as in CLib */\n#define HUGE_VAL __mwc_huge_val\n')
a=m.index('#ifndef __cplusplus\n#define isgreater(x,y)'); b=m.index('/* Some functions can be safely inlined'); c=m.rindex('#ifdef __cplusplus\n}')
isn='isgreater isgreaterequal isless islessequal islessgreater isunordered'.split()
L=''.join(f'int __mwc_{n}(double, double);\n#define {n}(x,y) __mwc_{n}(x,y)\n' for n in isn)
m=m[:a]+'#ifdef __SOFTFP__\n'+L+'#else\n'+m[a:b]+m[b:c]+'#endif /* __SOFTFP__ */\n\n'+m[c:]
wr('h/math',m)
for f in 'stdio stdlib time fenv complex'.split(): wr('h/'+f,put(rd('clib/h/'+f),'-DMWC_FPA' if f!='complex' else "-DMWC_FPA. With it, catan and\n   catanh give the wrong answers that CLib's do, on purpose: see MWCCLib's ReadMe"))
c=rd('h/complex') if 0 else open(O+'/h/complex',encoding='latin-1').read()	# cc 5.97 stops at its own __conj with /softfp, so conj is a function there
a=c.index('#define conj(z)'); b=c.index('   /* computes the complex conjugate'); c=c[:a]+'#ifndef __SOFTFP__\n'+c[a:b]+'#endif\n'+c[b:]; wr('h/complex',c)
# printf and scanf, from c.printf, c.fpprintf, c.scanf
top='''/* Made by make/gen.py from RISC_OSLib's c.%s (Apache licence: see LICENSE-RISC_OSLib).
   Changed for MWCCLib by Andrew Youll, December 2026: compiled /softfp; decimal through
   MWCCLib's own routines, not FPA's STFP and LDFP; uses nothing of CLib's that isn't in
   the program itself, so it works on a worker core. */
'''
own='''#define __system_io 1
#include <stdio.h>
#include <stdlib.h>
#define HOST_HAS_BCD_FLT 1
#define memclr(p,n) memset(p,0,n)
extern char __mwc_decimal_point;
static char *const decimal_pt = &__mwc_decimal_point;
#define decimal_point decimal_pt
'''
def clean(s): return re.sub(r'#define __system_io 1.*\n','',s).replace('#include "hostsys.h"\n','')
p=clean(rd('c/printf')); p=p[:p.index('static int no_fp_display')]
OLD="    case 'd':   while (v != 0)\n"; assert OLD in p	# (most numbers fit a word, and a 64-bit divide is slow with /softfp's -zpz0)
p=p.replace(OLD,"    case 'd':   if ((v >> 32) == 0)\n                {   unsigned int w = (unsigned int) v;\n                    while (w != 0)\n                    {   unsigned int q = w / 10U;\n                        buff[len++] = '0' + (char)(w - q * 10U);\n                        w = q;\n                    }\n                    break;\n                }\n                while (v != 0)\n",1)
p=p.replace('__vfprintf','__mwc__vfprintf')
p=re.sub(r'/\* HIDDEN EXPORTS \*/.*?#define _LJUSTIFY','/* The following macros must match those in fpprintf.c: */\nint __mwc__vfprintf(FILE *p, const char *fmt, va_list args, fp_print fp_display_fn, int lf_terminates);\n#define _LJUSTIFY',p,flags=re.S)
p+='''
/* what cc calls when the format has no floating point. (CLib's would be no use on a worker core) */
int _printf(const char *fmt, ...) { va_list a; int n; va_start(a, fmt); n = vfprintf(stdout, fmt, a); va_end(a); return n; }
int _fprintf(FILE *fp, const char *fmt, ...) { va_list a; int n; va_start(a, fmt); n = vfprintf(fp, fmt, a); va_end(a); return n; }
int _sprintf(char *buff, const char *fmt, ...) { va_list a; int n; va_start(a, fmt); n = vsprintf(buff, fmt, a); va_end(a); return n; }
int _snprintf(char *buff, size_t len, const char *fmt, ...) { va_list a; int n; va_start(a, fmt); n = vsnprintf(buff, len, fmt, a); va_end(a); return n; }
int _vfprintf(FILE *fp, const char *fmt, va_list a) { return vfprintf(fp, fmt, a); }
'''
wr('c/mwcprintf',top%'printf'+own+p)
q=clean(rd('c/fpprintf')).replace('__vfprintf','__mwc__vfprintf').replace('    _stfp(d, a);','    __mwc_stfp(d, a);')
q=q.replace('unsigned int a[3], w','unsigned int a[4], w').replace('    buff[20] = 0;\n    x = x<<1;','    buff[20] = \'0\' + a[3];             /* so that the 19th is rounded */\n    buff[21] = 0;\n    x = x<<1;'); assert 'a[4]' in q and 'buff[21]' in q
q=q.replace('typedef struct __extradata {void *dummy;} __extradata;','')
def one(s,a,b): assert s.count(a)==1,(s.count(a),a); return s.replace(a,b)
q=one(q,'''#define FLOATING_WIDTH 18       /* upper bound for sensible precision    */''','''#define FLOATING_WIDTH (__mwc_route ? 17 : 18)  /* CLib has 17 */''')
i=q.index('/* now choose either'); g=q[i:]
g=one(g,'''                        if (dx>=0)
/* Insert a decimal''','''                        if (!__mwc_route && dx>=len-1)   /* (CLib prints it wrong) */
/* More whole digits than were worked out: zeros, through the marker '<' */
                        {   int w;
                            for (w=0; w<len-1; w++) buff[w] = buff[w+1];
                            buff[len-1] = '<';
                            *lvbefore_dot = dx - len + 2;
                            if (flags&_VARIANT)
                            {   buff[len++] = *decimal_point;
                                if (*lvprecision > dx+1)
                                {   *lvafter_dot = *lvprecision - dx - 1;
                                    buff[len++] = '>';
                                }
                            }
                            break;
                        }
                        else if (dx>=0)
/* Insert a decimal''')
q=q[:i]+g
q=one(q,"                    len = *lvprecision + 2;\n                    /* Carry won't actually happen","                    len = *lvprecision + 2;\n                    buff[15] = 0;   /* MWCCLib: CLib forgets this, so %a could be rounded up by what was there */\n                    /* Carry won't actually happen")
wr('c/mwcfpprint',top%'fpprintf'+own+'extern int __mwc_route;           /* 1: FPA\'s answers wanted (c.mwcinit) */\nextern void __mwc_stfp(double d, unsigned int *a);\nchar __mwc_decimal_point = \'.\';\n'+q)
s=clean(rd('c/scanf')).replace('__backspace','__mwc_backspace')
def sub1(s,a,b): assert s.count(a)==1,(s.count(a),a); return s.replace(a,b)
i=s.index('static long int rd_real('); j=s.index('#else /* HOST_HAS_BCD_FLT */',i); r=s[i:j]
r=sub1(r,'    unsigned int a[3]; ','    char dg[800]; int nd = 0;     /* decimal digits, all that can matter */\n    unsigned int a[3]; ')
r=sub1(r,'            x2 = 10*x2 + scanf_intofdigit(ch);','            if (__mwc_route || x2 < 100000) x2 = 10*x2 + scanf_intofdigit(ch);')
r=sub1(r,'            if ((a[0] & 0xf00) == 0)','''            if (!ishex)
            {   if (nd == 0 && ch == '0') { if (flag & DOTSEEN) x -= 1; }
                else
                {   if (nd < 799) dg[nd++] = ch;
                    else if (ch != '0') dg[799] = '1', nd = 800;
                    if (!(flag & DOTSEEN)) x += 1;
                }
            }
            else if ((a[0] & 0xf00) == 0)''')
k=r.index('    if (a[0]==0 && a[1]==0 && a[2]==0) l ='); l=r.index('  lready:')
r=r[:k]+'''    if (ishex)
    {   if (a[0]==0 && a[1]==0 && a[2]==0) l = (flag & NUMNEG) ? -0.0 : 0.0;
        else l = cvthex(a, x, flag);
    }
    else
    {   int range = 0;
        while (nd > 0 && dg[nd-1] == '0') nd--;
        if (!__mwc_route && (flag & LONG) && nd <= 15 && x-nd >= -22 && x-nd <= 22)
        {   int i;                      /* both parts exact: one rounding */
            double p = 1.0;
            for (i = 0; i < nd; i++) l = l * 10.0 + (double)(dg[i] - '0');
            for (i = x < nd ? nd - x : x - nd; i > 0; i--) p *= 10.0;
            l = x < nd ? l / p : l * p;
        }
        else
        {   range = !(flag & LONG);
            l = __mwc_dtod(dg, nd, x, &range);
            if (range)
            {   errno = ERANGE;
                if (l > 1.0) l = HUGE_VAL;
            }
        }
        if ((flag & NUMNEG) && range != 3) l = -l;   /* (3: CLib gives 0.0) */
    }
'''+r[l:]
s=s[:i]+r+s[j:]
a=s.index('static unsigned long int _strtoul('); b=s.index('double atof('); c=s.index('int atoi(')
s=s[:a]+s[b:c]
s=s.replace('extern int __mwc_backspace(FILE *stream);','''static int __mwc_backspace(FILE *stream)
{   if (!(stream->__flag & _IOEOF) && stream->__ptr > stream->__base)
    {   ++(stream->__icnt); --(stream->__ptr); return 0; }
    return EOF;
}
extern int __mwc_fpa;             /* 1: no VFP */
extern int __mwc_route;           /* 1: FPA's answers wanted (c.mwcinit) */
extern double __mwc_dtod(const char *digits, int n, int x, int *range);''')
for t,c in(('double','lf'),('float','f')):
    s=one(s,'res = sscanf(nptr, "%%%s%%n", &%s, &nchars);\n'%(c,t[0]),'res = sscanf(nptr, "%%%s%%n", &%s, &nchars);\n    if (res<1 && !__mwc_route && (res = bare_e(nptr)) > 0)      /* "1e": just the 1 */\n    {   char fmt[20];\n        sprintf(fmt, "%%%%%%d%s%%%%n", res);\n        res = sscanf(nptr, fmt, &%s, &nchars);\n    }\n'%(c,t[0],c,t[0]))
s=one(s,'double strtod(','''/* how many characters come before an 'e' (or a 'p' in hex), white space not counted */
static int bare_e(const char *s)
{   int n = 0, hex;
    while (isspace(*s)) s++;
    if (*s == '+' || *s == '-') s++, n++;
    hex = s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
    if (hex) s += 2, n += 2;
    for (; isdigit(*s) || *s == '.' || *s == *decimal_point || hex && isxdigit(*s); s++) n++;
    return n > 0 && (hex ? *s == 'p' || *s == 'P' : *s == 'e' || *s == 'E') ? n : 0;
}

double strtod(''')
s=one(s,'''    if (fetestexcept(FE_UNDERFLOW|FE_OVERFLOW))
        errno = ERANGE;''','''    if (fetestexcept(FE_UNDERFLOW|FE_OVERFLOW))
        errno = ERANGE;
    /* sums without VFP don't set those (FPA's answers do) */
    if (__mwc_fpa && !__mwc_route && (double) f != l && (isfinite(l) && isinf(f) || fabs(f) < 1.1754943508222875e-38))
        errno = ERANGE;''')
wr('c/mwcscanf',top%'scanf'+'/* (by these names, so that s.mwcmisc99 is only linked for the program) */\n'+''.join(f'#define {n} __mwc_{n}\n' for n in 'feholdexcept fetestexcept fesetenv feclearexcept'.split())+own+s)
# the stub for CLib's chunk 4, less its eight FPA conversions
e=rd('kernel/s/k_entries2'); n=re.findall(r'^\s+Entry\s+(\w+)',e,re.M); fp=[x for x in n if re.match(r'_ll_(uto|sto|ufrom|sfrom)_',x)]
assert len(n)==50 and len(fp)==8,(len(n),fp)
S='''; Copyright 2002 Pace Micro Technology plc
; Copyright (C) Acorn Computers Ltd., 2002.
; Made by make/gen.py from RISC_OSLib's kernel.s.k_entries2 (Apache licence: see LICENSE-RISC_OSLib).
; Changed for MWCCLib by Andrew Youll, December 2026.
; CLib's entry chunk 4, in place of the one in C:o.stubs. The eight conversions between
; 64-bit whole numbers and double or float keep their places but have new names: CLib's use
; FPA when the answer isn't exact, and MWCCLib's (s.mwccore) are linked instead.
        AREA    |Stub$$Init|, CODE, READONLY
        DCD     4
        DCD     |mwc_entries2_start|
        DCD     |mwc_entries2_end|
        DCD     0
        DCD     0
        AREA    |Stub$$Entries|, CODE, READONLY
|mwc_entries2_start|
'''
for x in n:
    y='__mwc_fpa'+x if x in fp else x; S+=f'        EXPORT  |{y}|\n|{y}|\n'+'        MOV     pc, #0'+(f'                  ; {x}' if x in fp else '')+'\n'
S+='|mwc_entries2_end|\n        %       |mwc_entries2_end| - |mwc_entries2_start|\n        END\n'
wr('s/mwcstub2',S)

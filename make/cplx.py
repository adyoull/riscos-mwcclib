#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# Complex numbers for cc /softfp: cplx.py RISC_OSLib OUT  makes c.mwccxop, c.mwccxfn, s.mwccxcmp
# cc passes a complex number as two doubles (or floats) and has one back in a1-a4 (a1,a2); it calls _cxd_xxx, _cxf_xxx
import sys,re
R,O=sys.argv[1:3]
H='/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */\n/* MWCCLib: made by make/cplx.py. Do not edit. %s */\n'
o=[H%'What cc calls for sums with complex numbers (/softfp)','#include <math.h>\n#include <complex.h>\n#include <float.h>\n#define W(x) (*(float *) &(x))\n']
for t,T,F,p,w in(('double','d','','double',''),('float','f','f','int','W')):
    # (a float parameter comes as a double, but these are given floats: so ints, and W() looks at one as a float)
    o.append(f'''
#define N(a,b) (({t} complex) ((a) + I * (b)))
{t} complex _cx{T}_add ({p} a, {p} b, {p} c, {p} d) {{ return N ({w}(a) + {w}(c), {w}(b) + {w}(d)); }}
{t} complex _cx{T}_sub ({p} a, {p} b, {p} c, {p} d) {{ return N ({w}(a) - {w}(c), {w}(b) - {w}(d)); }}
{t} complex _cx{T}_neg ({p} a, {p} b) {{ return N (-{w}(a), -{w}(b)); }}
{t} complex _cx{T}_rsb ({p} a, {p} b, {p} c, {p} d) {{ return N ({w}(c) - {w}(a), {w}(d) - {w}(b)); }}
{t} complex _cx{T}_addr ({p} a, {p} b, {p} r) {{ return N ({w}(a) + {w}(r), {w}(b)); }}
{t} complex _cx{T}_addi ({p} a, {p} b, {p} i) {{ return N ({w}(a), {w}(b) + {w}(i)); }}
{t} complex _cx{T}_subr ({p} a, {p} b, {p} r) {{ return N ({w}(a) - {w}(r), {w}(b)); }}
{t} complex _cx{T}_subi ({p} a, {p} b, {p} i) {{ return N ({w}(a), {w}(b) - {w}(i)); }}
{t} complex _cx{T}_rsbr ({p} a, {p} b, {p} r) {{ return N ({w}(r) - {w}(a), -{w}(b)); }}
{t} complex _cx{T}_rsbi ({p} a, {p} b, {p} i) {{ return N (-{w}(a), {w}(i) - {w}(b)); }}
{t} complex _cx{T}_mulr ({p} a, {p} b, {p} r) {{ return N ({w}(a) * {w}(r), {w}(b) * {w}(r)); }}
{t} complex _cx{T}_muli ({p} a, {p} b, {p} i) {{ return N (-({w}(b) * {w}(i)), {w}(a) * {w}(i)); }}
{t} complex _cx{T}_divr ({p} a, {p} b, {p} r) {{ return N ({w}(a) / {w}(r), {w}(b) / {w}(r)); }}
{t} complex _cx{T}_divi ({p} a, {p} b, {p} i) {{ return N ({w}(b) / {w}(i), -({w}(a) / {w}(i))); }}
{t} complex _cx{T}_mul1i ({p} a, {p} b) {{ return N (-{w}(b), {w}(a)); }}
{t} complex _cx{T}_div1i ({p} a, {p} b) {{ return N ({w}(b), -{w}(a)); }}
{t} complex _cx{T}_from_r ({p} r) {{ return N ({w}(r), ({t}) 0); }}
{t} complex _cx{T}_from_i ({p} i) {{ return N (({t}) 0, {w}(i)); }}
int __mwc_cx{T}_eq ({p} a, {p} b, {p} c, {p} d) {{ return {w}(a) == {w}(c) && {w}(b) == {w}(d); }}
{t} (creal{F}) ({t} complex z) {{ return creal{F} (z); }}
{t} (cimag{F}) ({t} complex z) {{ return cimag{F} (z); }}
{t} complex (conj{F}) ({t} complex z) {{ return N (creal{F} (z), -cimag{F} (z)); }}
#undef N''')
o.append('''
/* With -DMWC_FPA: what CLib does, in FPA's extended precision (s.mwxfpa, through s.mwccxx: 0 multiply, 1 divide) */
extern int __mwc_route; extern void (*const __mwc_cxx[5]) (double *, int);
#define AS_FPA(n,s,T,a,b,c,d) if (__mwc_route) { double v[4], x, y; v[0] = a; v[1] = b; v[2] = c; v[3] = d; __mwc_cxx[n] (v, s); x = v[0]; y = v[1]; return (T complex) (x + I * y); }

float complex _cxd_to_cxf (double a, double b) { float x = (float) a, y = (float) b; return (float complex) (x + I * y); }
double complex _cxf_to_cxd (int a, int b) { return (double) W (a) + I * (double) W (b); }

/* C99's G.5.1: when both parts come out as NaN, see if an infinity was lost on the way */
#define BOX(x) (x = __copysignd (isinf (x) ? 1.0 : 0.0, x))
#define FLAT(x) if (isnan (x)) x = __copysignd (0.0, x)
double complex _cxd_mul (double a, double b, double c, double d)
{
    double ac, bd, ad, bc, x, y;
    AS_FPA (0, 0, double, c, d, a, b)	/* (cc gives them the other way round from FPA: it matters for which NaN comes out) */
    ac = a * c; bd = b * d; ad = a * d; bc = b * c; x = ac - bd; y = ad + bc;
    if (x != x && y != y)
    {
        int again = 0;
        if (isinf (a) || isinf (b)) { BOX (a); BOX (b); FLAT (c); FLAT (d); again = 1; }
        if (isinf (c) || isinf (d)) { BOX (c); BOX (d); FLAT (a); FLAT (b); again = 1; }
        if (!again && (isinf (ac) || isinf (bd) || isinf (ad) || isinf (bc)))
        { FLAT (a); FLAT (b); FLAT (c); FLAT (d); again = 1; }
        if (again) { x = INFINITY * (a * c - b * d); y = INFINITY * (a * d + b * c); }
    }
    return x + I * y;
}
/* G.5.1's division, with the numbers scaled if a product of two could overflow or vanish */
double __mwc_scalbn (double, int); int __mwc_ilogb (double);
#define EXPO(x) ((*(unsigned int *) &(x) >> 20) & 0x7FF)
#define MILD(x) (EXPO (x) - 623 <= 800 || x == 0)
static int scale (double *a, double *b)		/* the bigger one to between 1 and 2, if they're finite and not both 0 */
{
    unsigned int e = EXPO (*a), f = EXPO (*b); int n;
    if (e == 0x7FF || f == 0x7FF || (*a == 0 && *b == 0)) return 0;
    n = e > f ? __mwc_ilogb (*a) : f > e ? __mwc_ilogb (*b) : e ? (int) e - 1023 : __mwc_ilogb (fabs (*a) > fabs (*b) ? *a : *b);
    *a = __mwc_scalbn (*a, -n); *b = __mwc_scalbn (*b, -n); return n;
}
double complex _cxd_div (double a, double b, double c, double d)
{
    double q, x, y, m; int n = 0;
    AS_FPA (1, 0, double, a, b, c, d)
    if (!(MILD (a) && MILD (b) && MILD (c) && MILD (d))) n = scale (&a, &b) - scale (&c, &d);
    q = c * c + d * d;
    x = a * c + b * d; y = b * c - a * d;
    if (q != 0) { x /= q; y /= q; if (n) { x = __mwc_scalbn (x, n); y = __mwc_scalbn (y, n); } }
    else if (a == a || b == b) { m = a == a && b == b ? 1 / q : INFINITY; m = __copysignd (m, c); x = m * a; y = m * b; return x + I * y; }
    if (x != x && y != y)
    {
        if ((isinf (a) || isinf (b)) && isfinite (c) && isfinite (d))
        { BOX (a); BOX (b); x = INFINITY * (a * c + b * d); y = INFINITY * (b * c - a * d); }
        else if ((isinf (c) || isinf (d)) && isfinite (a) && isfinite (b))
        { BOX (c); BOX (d); x = 0.0 * (a * c + b * d); y = 0.0 * (b * c - a * d); }
    }
    return x + I * y;
}
/* a float's sums can't overflow a double, or lose anything in one */
float complex _cxf_mul (int a, int b, int c, int d) { AS_FPA (0, 1, float, W (c), W (d), W (a), W (b)) return (float complex) _cxd_mul (W (a), W (b), W (c), W (d)); }
float complex _cxf_div (int a, int b, int c, int d) { AS_FPA (1, 1, float, W (a), W (b), W (c), W (d)) return (float complex) _cxd_div (W (a), W (b), W (c), W (d)); }
double complex _cxd_rdv (double a, double b, double c, double d) { return _cxd_div (c, d, a, b); }
float complex _cxf_rdv (int a, int b, int c, int d) { return _cxf_div (c, d, a, b); }
''')
open(O+'/c/mwccxop','w').write('\n'.join(o))

NEWF='''extern double __mwc_hypot(double, double);
extern float __mwc_hypotf(float, float);
extern int __mwc_route;		/* 1: -DMWC_FPA, so CLib's mistakes are wanted (c.mwcinit) */
extern void (*const __mwc_cxx[5])(double *, int);	/* CLib's own, in FPA's extended precision (s.mwccxx: 2 log |z|, 3 csqrt, 4 carg) */
/* <math.h>'s, but with C99's infinities and NaNs in place of HUGE_VAL. The plain names, so that -DMWC_FPA's
   are used if they're wanted; not log1p, as a program can have one of its own */
extern double (*const __mwc_cxr[8])(double);		/* and its sin, cos, tan, sqrt, exp, cosh, sinh, tanh (s.mwccxx) */
#define RAW(n) if (__mwc_route) return __mwc_cxr[n](x)
static double cx_none(void) { double x = INFINITY; return x - x; }	/* too big for CLib's sin: an invalid operation, as with FPA */
static double cx_sin(double x) { RAW(0); if (isfinite(x)) { x = sin(x); return fabs(x) > 1 ? cx_none() : x; } return x - x; }
static double cx_cos(double x) { RAW(1); if (isfinite(x)) { x = cos(x); return fabs(x) > 1 ? cx_none() : x; } return x - x; }
static double cx_tan(double x) { RAW(2); if (isfinite(x)) { x = tan(x); return x == -DBL_MAX ? cx_none() : x; } return x - x; }
static double cx_sqrt(double x) { RAW(3); return isless(x, INFINITY) ? sqrt(x) : x; }
static double cx_exp(double x) { RAW(4); return isnan(x) ? x : x < 709 ? x > -800 ? exp(x) : 0.0 : (x < 800 ? exp(x - 2) : x * 0x1p1023) * 0x1.D8E64B8D4DDAEp+2; }
static double cx_half(double x) { double h = cx_exp(x * 0.5); return 0.5 * h * h; }
static double cx_cosh(double x) { RAW(5); x = fabs(x); return isnan(x) ? x : x < 700 ? cosh(x) : cx_half(x); }
static double cx_sinh(double x) { RAW(6); return isnan(x) ? x : fabs(x) < 700 ? sinh(x) : x > 0 ? cx_half(x) : -cx_half(-x); }
static double cx_tanh(double x) { RAW(7); return isnan(x) ? x : fabs(x) < 30 ? tanh(x) : __copysignd(1.0, x); }
static double cx_log1p(double x) { double u = 1 + x; return u == 1 ? x : log(u) - ((u - 1) - x) / u; }
static double cx_atan2(double y, double x)
{
    double r;
    if (isnan(x) || isnan(y)) return x + y;
    if (isinf(x)) r = isinf(y) ? (x > 0 ? _pi_4 : _3pi_4) : x > 0 ? 0 : _pi_;
    else if (isinf(y)) r = _pi_2;
    else if (y == 0) r = signbit(x) ? _pi_ : 0;
    else r = fabs(atan2(y, x));	/* (its sign is lost if y / x vanishes) */
    return __copysignd(r, y);
}
#define NEG(z) neg(z)
static double complex neg(double complex z) { double x = -creal(z), y = -cimag(z); return x + I * y; }
'''
s=open(R+'/c/complex',encoding='latin-1').read()
i=s.index('/* complex.c:'); s=s[:i]+'''/* Changed for MWCCLib by Andrew Youll, December 2026, by make/cplx.py: compiled /softfp, with MWCCLib's own maths
   functions; csqrt, cabs, carg, cproj and __log_cabs are here in C; no unary minus on a complex number, as cc 5.97 loses
   the imaginary part of one with /softfp; no real minus an imaginary, which cc 5.97 makes x + 0i; and catanh (so catan as well) is right for a negative number: CLib's calls casinh,
   and so does this with -DMWC_FPA. CLib's cproj gives back what is left in F0 and F1, which can't be copied. */
'''+s[i:]
def r(a,b,n=None):
    global s
    c=s.count(a); assert c and (n is None or c==n),(a,c); s=s.replace(a,b)
r('return -casinh(-z);\n    if (signbit(y)) return conj(catanh','return NEG(__mwc_route ? casinh(NEG(z)) : catanh(NEG(z)));	/* (-DMWC_FPA: CLib\'s mistake) */\n    if (signbit(y)) return conj(catanh',1)
for f in 'casinh csinh ctanh'.split(): r(f'return -{f}(-z);',f'return NEG({f}(NEG(z)));',1)
s=re.sub(r'extern double _new_\w+\(double x\);\n','',s)
s=re.sub(r'__d_(sin|cos|tan|exp|sqrt)\b',r'cx_\1',s); s=re.sub(r'_new_(sinh|cosh|tanh)\b',r'cx_\1',s)
r('extern double __log_cabs(double complex);',NEWF+'static double __log_cabs(double complex);',1)
r('r = I*0*cx_sin(2*y);','r = I*(0*cx_sin(2*y));	/* (cc 5.97 stops at an imaginary times a real, unless it is I) */',1)
s=re.sub(r'(\S+|\([^()]*\)) - I ?\* ?(\w+)',lambda m:f'CMPLX({m[1]}, -{m[2]})' if m[2]!='0' else f'CMPLX({m[1]}, -0.0)',s)
s=s.replace('return CMPLX(','return CMPLX(')
r('return cx_cos(y) + I*cx_sin(y); /*','if (__mwc_route) return CMPLX(-cx_cos(y), cx_sin(y));	/* (CLib\'s NaN is negative) */\n        return cx_cos(y) + I*cx_sin(y); /*',1)
r('/* end of complex.c */','''/* The rest are in s.cxsupport in CLib, for FPA */
double cabs(double complex z) { return __mwc_hypot(creal(z), cimag(z)); }
float cabsf(float complex z) { return __mwc_route ? __mwc_hypotf(crealf(z), cimagf(z)) : (float) __mwc_hypot(crealf(z), cimagf(z)); }
double carg(double complex z)
{
    if (__mwc_route) { double v[2]; v[0] = cimag(z); v[1] = creal(z); __mwc_cxx[4](v, 0); return v[0]; }
    return cx_atan2(cimag(z), creal(z));
}
float cargf(float complex z)
{
    if (__mwc_route) { double v[2]; v[0] = cimagf(z); v[1] = crealf(z); __mwc_cxx[4](v, 1); return (float) v[0]; }
    return (float) cx_atan2(cimagf(z), crealf(z));
}
double complex cproj(double complex z)
{
    if (isinf(creal(z)) || isinf(cimag(z))) return INFINITY + I * __copysignd(0.0, cimag(z));
    return z;
}
float complex cprojf(float complex z) { return (float complex) cproj(z); }

/* log |z|, with nothing lost near |z| = 1 and no overflow */
static double __log_cabs(double complex z)
{
    double x = fabs(creal(z)), y = fabs(cimag(z)), h;
    if (__mwc_route) { double v[2]; v[0] = x; v[1] = y; __mwc_cxx[2](v, 0); return v[0]; }
    if (isnan(x) || isnan(y)) return isinf(x) || isinf(y) ? INFINITY : x + y;
    if (x < y) { h = x; x = y; y = h; }
    if (x > 0.5 && x < 2) return 0.5 * cx_log1p((x - 1) * (x + 1) + y * y);
    h = __mwc_hypot(x, y);
    if (h == 0) return -1 / h;		/* -infinity, or division by zero */
    if (isinf(h) || isnan(h))
    {   if (!isfinite(x) || !isfinite(y)) return h;
        return log(__mwc_hypot(x / 2, y / 2)) + 0x1.62E42FEFA39EFp-1;
    }
    return log(h);
}

double complex csqrt(double complex z)
{
    double x = creal(z), y = cimag(z), a, b, w, k = 1;
    if (__mwc_route) { double v[2]; v[0] = x; v[1] = y; __mwc_cxx[3](v, 0); return CMPLX(v[0], v[1]); }
    if (y == 0)
    {   if (isnan(x)) return x + I * x;
        if (x < 0) return 0 + I * __copysignd(cx_sqrt(-x), y);
        return fabs(cx_sqrt(x)) + I * y;
    }
    if (isinf(y)) return INFINITY + I * y;
    if (isnan(x)) return x + I * x;
    if (isinf(x))
    {   if (isnan(y)) return x > 0 ? x + I * y : y + I * x;
        return x > 0 ? x + I * __copysignd(0.0, y) : 0 + I * __copysignd(INFINITY, y);
    }
    if (isnan(y)) return y + I * y;
    a = fabs(x); b = fabs(y);
    if (a > 0x1p1020 || b > 0x1p1020) { a *= 0x1p-4; b *= 0x1p-4; k = 4; }
    else if (a < 0x1p-1000 && b < 0x1p-1000) { a *= 0x1p100; b *= 0x1p100; k = 0x1p-50; }
    w = cx_sqrt((a + __mwc_hypot(a, b)) * 0.5);
    b = b / w * 0.5 * k; w *= k;
    return x >= 0 ? w + I * __copysignd(b, y) : b + I * __copysignd(w, y);
}
float complex csqrtf(float complex z)
{
    if (__mwc_route) { double v[2]; float x, y; v[0] = crealf(z); v[1] = cimagf(z); __mwc_cxx[3](v, 1); x = (float) v[0]; y = (float) v[1]; return CMPLXF(x, y); }
    return (float complex) csqrt(z);
}

/* end of complex.c */''',1)
open(O+'/c/mwccxfn','w',encoding='latin-1').write(s)

a=['; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).','; MWCCLib: made by make/cplx.py. Do not edit.','; cc compares complex numbers with these: EQ if they are equal, and no register is changed',
   '        AREA    |C$$code|, CODE, READONLY','        IMPORT  |__mwc_cxd_eq|','        IMPORT  |__mwc_cxf_eq|']
def fn(n,b): a.extend([f'        EXPORT  |{n}|',f'|{n}|']+['        '+x for x in b])
top='STMFD   sp!, {a1-a4,ip,lr}'; end=['CMP     a1, #1','LDMFD   sp!, {a1-a4,ip,pc}']
def dd(n,g):		# (its other number is at sp + 40 once these are saved)
    fn(n,[top,'SUB     sp, sp, #16']+g+['ADD     ip, sp, #16','LDMIA   ip, {a1-a4}','BL      |__mwc_cxd_eq|','ADD     sp, sp, #16']+end)
dd('_cxd_cmp',['ADD     ip, sp, #40','LDMIA   ip, {a1-a4}','STMIA   sp, {a1-a4}'])
dd('_cxd_cmpr',['ADD     ip, sp, #40','LDMIA   ip, {a1,a2}','MOV     a3, #0','MOV     a4, #0','STMIA   sp, {a1-a4}'])
dd('_cxd_cmpi',['ADD     ip, sp, #40','LDMIA   ip, {a3,a4}','MOV     a1, #0','MOV     a2, #0','STMIA   sp, {a1-a4}'])
fn('_cxf_cmp',[top,'BL      |__mwc_cxf_eq|']+end)
fn('_cxf_cmpr',[top,'MOV     a4, #0','BL      |__mwc_cxf_eq|']+end)
fn('_cxf_cmpi',[top,'MOV     a4, a3','MOV     a3, #0','BL      |__mwc_cxf_eq|']+end)
open(O+'/s/mwccxx','w').write('''; Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
; MWCCLib: made by make/cplx.py. Do not edit.
; For c.mwccxop and c.mwccxfn: CLib's own sums with complex numbers, which only a program compiled with -DMWC_FPA has
; (s.mwxfpa). WEAK: 0 in one that hasn't, and nothing calls them there
        AREA    |C$$data$$MWCcx|, DATA, READONLY
        EXPORT  |__mwc_cxx|
|__mwc_cxx|
'''+''.join(f'        IMPORT  |__mwf_cx_{n}|, WEAK\n        DCD     |__mwf_cx_{n}|\n' for n in 'mul div logabs sqrt pol'.split())+'''        EXPORT  |__mwc_cxr|
|__mwc_cxr|
'''+''.join(f'        IMPORT  |{n}|, WEAK\n        DCD     |{n}|\n' for n in '__mwf_d_sin __mwf_d_cos __mwf_d_tan __mwf_d_sqrt __mwf_d_exp _new_cosh _new_sinh _new_tanh'.split())+'        END\n')
a.append('        END'); open(O+'/s/mwccxcmp','w').write('\n'.join(a)+'\n')

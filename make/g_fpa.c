/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* Parts are from RISC_OSLib's clib.s.cl_body and s.mathasm: Copyright 1996 Acorn Computers Ltd,
   Copyright (C) Acorn Computers Ltd., 1988, Copyright 2004 Castle Technology Ltd.
   Apache licence 2.0, see LICENSE-RISC_OSLib. Changed for MWCCLib by Andrew Youll, December 2026. */
/* CLib's maths functions as FPA gives them (from its cl_body and mathasm, with FPEmulator's
   methods: trans.h), in whole numbers: any ARMv4, any core. Errors as with FPA's traps. */
#include "ext.h"
#include "trans.h"
#include "api.h"
typedef u64 D; typedef u32 F;
#define X_(n) __attribute__ ((used, noinline, visibility ("default"), section (".text.X_" #n))) X_##n
extern void imp___mwc_fpraise (int f) __attribute__ ((visibility ("hidden")));	/* note the flags; stop if they trap */
extern void imp___mwc_seterr (int e) __attribute__ ((visibility ("hidden")));
#define W(a) ((a) << 32 | (a) >> 32)	/* the high word is in r0 */
static F fbits (u64 b) { u32 h = b >> 32, s = h & 0x80000000u; int e = (h >> 20 & 0x7FF) - 1023 + 127; u32 m; if (!(b << 1)) return s; if (e >= 255) return s | 0x7F800000 | (u32) ((b & 0xFFFFFFFFFFFFFull) >> 29); m = (u32) (b >> 29) & 0x7FFFFF; if (e <= 0) return s | (m | 0x800000) >> (1 - e); return s | (u32) e << 23 | m; }
#include "dec.h"
static D fin (u64 r, u32 f) { if (f & F_OF) f |= F_IX; if (f) imp___mwc_fpraise (f); return W (r); }
static F finf (u64 r, u32 f) { if (f & F_OF) f |= F_IX; if (f) imp___mwc_fpraise (f); return fbits (r); }
static u64 narrow (u64 b, u32 *f) { R r; if (ISNAN (b)) return q (b) & ~0x1FFFFFFFull; if (ISINF (b)) return b; r.x = fromd (b); r.st = 0; return tod (r, 1, f); }
/* a float argument comes as a double: MVFS, errors and all */
static u64 nar (D a) { u64 b = W (a); u32 f = 0; if (ISSN (b)) f = F_IV; b = narrow (b, &f); if (f) imp___mwc_fpraise (f); return b; }
static R mulr (X a, X b) { R r; u32 f = 0; r.x = mul (a, b, ZERO, &f); r.st = !!(f & F_IX); return r; }
#include "cx.h"
#define ERN(e,r) { u64 v = r; if (e) imp___mwc_seterr (e); return W (v); }
D X_(exp) (D a) { int e; ERN (e, c_exp (W (a), &e)) }
D X_(sin) (D a) { int e; ERN (e, c_sin (W (a), 0, &e)) }
D X_(cos) (D a) { int e; ERN (e, c_sin (W (a), 1, &e)) }
D X_(tan) (D a) { int e; ERN (e, c_tan (W (a), &e)) }
D X_(asin) (D a) { int e; ERN (e, c_asin (W (a), 0, &e)) }
D X_(acos) (D a) { int e; ERN (e, c_asin (W (a), 1, &e)) }
D X_(pow) (D a, D b) { int e; ERN (e, c_pow (W (a), W (b), &e)) }
D X_(log) (D a) { int e; u32 f = 0; u64 b = W (a), r; if (ISSN (b)) return fin (q (b), F_IV); r = c_log (b, 0, &e, &f); if (e) imp___mwc_seterr (e); return fin (r, f); }
D X_(log10) (D a) { int e; u32 f = 0; u64 b = W (a), r; if (ISSN (b)) return fin (q (b), F_IV); r = c_log (b, 1, &e, &f); if (e) imp___mwc_seterr (e); return fin (r, f); }
D X_(atan) (D a) { u32 f = 0; u64 b = W (a), r; if (ISSN (b)) return fin (q (b), F_IV); r = c_atan (b, &f); return fin (r, f); }
D X_(__mwc_xsqrt) (D a)
{
  u64 b = W (a); R r; u32 f = 0;
  if (ISSN (b)) return fin (b, F_IV);
  if (ISNAN (b)) return W (q (b));
  if (!(b << 1)) return a;
  if (b >> 63) { imp___mwc_seterr (E_DOM); return W (SGN | DHUGE); }
  if (ISINF (b)) return a;
  r.x = sqrtx (fromd (b), ZERO, &f); r.st = !!(f & F_IX); f = 0; { u64 v = tod (r, 0, &f); return fin (v, f); }
}
/* the instructions as they are, for the others: 0 to 9 LGN LOG EXP SIN COS TAN ASN ACS ATN SQT */
static u64 ins (u64 b, int op, int sgl, u32 *f)
{
  R a; u32 g = 0; int ok = 1; X x;
  if (ISSN (b)) { *f |= F_IV; return q (b); }
  if (ISNAN (b)) return q (b);
  x = fromd (b);
  if (op < 2) { if (!x.m) { *f |= F_DZ; return SGN | DINF; } if (x.s) ok = 0; else if (ISINF (b)) return b; else a = lgn (x, op, 0, &g); }
  else if (op == 2) { if (ISINF (b)) return b >> 63 ? 0 : b; if (!x.m) return 0x3FF0000000000000ull; a = expx (x, &g); }
  else if (op == 8) { if (!x.m) return b; a = atn (x, ISINF (b), &g); }
  else if (op == 9) { if (!x.m) return b; if (x.s) ok = 0; else if (ISINF (b)) return b; else { a.x = sqrtx (x, ZERO, &g); a.st = !!(g & F_IX); } }
  else if (!x.m && op != 7) return op == 4 ? 0x3FF0000000000000ull : b;
  else if (ISINF (b)) ok = 0;
  else ok = op == 5 ? tanx (x, &a, &g) : op < 5 ? sincos (x, op == 4, &a, &g) : asnacs (x, op == 7, &a, &g);
  if (!ok) { *f |= F_IV; if (op > 4 && op < 8 && !ISINF (b)) return op == 5 ? (b & SGN) | WHY (0x12) : op == 6 ? SGN | WHY (0x14) : WHY (0x14); return op == 9 ? SGN | WHY (0x0B) : WHY (op < 2 ? 0x18 : op > 5 ? 0x15 : (op == 5 ? 0x13 : 0x10 + ISINF (b))); }
  return tod (a, sgl, f);
}
#define FI(n,op) F X_(n) (D a) { u32 f = 0; u64 r = ins (nar (a), op, 1, &f); return finf (r, f); }
FI (logf, 0) FI (log10f, 1) FI (expf, 2) FI (sinf, 3) FI (cosf, 4) FI (tanf, 5) FI (asinf, 6) FI (acosf, 7) FI (atanf, 8) FI (sqrtf, 9)
/* what CLib's own C calls: the instruction, traps and all */
#define DI(n,op) D X_(__mwc_d_##n) (D a) { u32 f = 0; u64 r = ins (W (a), op, 0, &f); return fin (r, f); }
DI (log, 0) DI (exp, 2) DI (sin, 3) DI (cos, 4) DI (tan, 5) DI (sqrt, 9)
F X_(powf) (D a, D b) { u32 f = 0; u64 x = nar (a), y = nar (b), r = i_pow (x, y, 1, &f); return finf (r, f); }
static const X L2E = K (00003FFF, B8AA3B29, 5C17F0BC), LE2 = K (00003FFE, B17217F7, D1CF79AC), THIRD = K (00003FFD, AAAAAAAA, AAAAAAAB);
static u64 xexp2 (u64 b, int sgl, u32 *f)
{
  R r; u32 g = 0; X x; s32 n;
  if (ISNAN (b) || ISINF (b)) return ins (b, 2, sgl, f);
  x = fromd (b); n = fix (x, &g);
  if (!g) { if (n < -5000) n = -5000; if (n > 5000) n = 5000; r.x = ONE; r.x.e += n; r.st = 0; return tod (r, sgl, f); }
  g = 0; x = mul (x, LE2, NEAR, &g); if (g & F_IX) imp___mwc_fpraise (F_IX); return tod (expx (x, &g), sgl, f);	/* (noted even if it's then too big) */
}
D X_(exp2) (D a) { u32 f = 0; u64 r = xexp2 (W (a), 0, &f); return fin (r, f); }
F X_(exp2f) (D a) { u32 f = 0; u64 r = narrow (W (a), &f); f = ISINF (r) || !(r << 1) ? 0 : f & F_IX; r = xexp2 (r, 1, &f);	/* (narrowed with errors off) */ return finf (r, f); }
D X_(log2) (D a)
{
  u64 b = W (a); u32 f = 0; X x = fromd (b);
  if (ISNAN (b) || !x.m || x.s) { u64 r = ins (b, 0, 0, &f); return fin (r, f); }
  if (ISINF (b)) return a;
  if (x.m == 1ull << 63) { R r; r.x = flt (x.e - 16383); r.st = 0; return W (tod (r, 0, &f)); }
  { u32 g = 0; u64 r = tod (mulr (lgn (x, 0, 1, &g).x, L2E), 0, &f); return fin (r, f | F_IX); }
}
/* for a power of 2 CLib takes a float's exponent for a double's: log2f (8) is -893 */
F X_(log2f) (D a)
{
  u64 b = nar (a); u32 f = 0; X x = fromd (b); R r;
  if (ISNAN (b) || !x.m || x.s) { u64 v = ins (b, 0, 1, &f); return finf (v, f); }
  if (ISINF (b)) r.x = flt (255 - 1023);
  else if (x.m == 1ull << 63) r.x = flt (x.e - 16383 + 127 - 1023);
  else { u32 g = 0; u64 v = tod (mulr (lgn (x, 0, 1, &g).x, L2E), 1, &f); return finf (v, f | F_IX); }
  r.st = 0; return fbits (tod (r, 1, &f));
}
static u64 xcbrt (u64 b, int sgl, u32 *fl)
{
  u32 f = 0; X x = fromd (b); R r; int s = x.s;
  if (ISSN (b)) { imp___mwc_fpraise (F_IV); return b; }
  if (ISNAN (b) || !x.m || ISINF (b)) return b;
  x.s = 0; if (!cmp (x, ONE)) return b;
  r = powx (x, THIRD, &f); r.x.s = s; return tod (r, sgl, fl);
}
D X_(cbrt) (D a) { u32 f = 0; u64 r = xcbrt (W (a), 0, &f); return fin (r, f); }
F X_(cbrtf) (D a) { u32 f = 0; u64 r = xcbrt (nar (a), 1, &f); return finf (r, f); }
static u64 xhypot (u64 a, u64 b, int sgl, u32 *fl)
{
  u32 g = 0, *f = &g; X x, y, r; R z; u64 t;
  a &= ~SGN; b &= ~SGN;
  if (ISSN (a) || ISSN (b)) *fl |= F_IV;
  if (ISNAN (a) || ISNAN (b)) { if (ISINF (a)) return a; if (ISINF (b)) return b; return ISNAN (a) ? q (a) : q (b); }
  if (a < b) { t = a; a = b; b = t; }
  if (!a || ISINF (a)) return a;
  x = fromd (a); y = fromd (b); r = D3 (y, x); r = N3 (r, r); r = A3 (r, ONE); r = sqrtx (r, NEAR, f);
  z = mulr (x, r); if (g & F_IX) imp___mwc_fpraise (F_IX); return tod (z, sgl, fl);
}
D X_(hypot) (D a, D b) { u32 f = 0; u64 r = xhypot (W (a), W (b), 0, &f); return fin (r, f); }
F X_(hypotf) (D a, D b) { u32 f = 0; u64 x = nar (a), y = nar (b), r = xhypot (x, y, 1, &f); return finf (r, f); }
static u64 xlog1p (u64 b, int sgl, u32 *fl)
{
  u32 g = 0, *f = &g; X x, y, mh = HALF; R r; mh.s = 1;
  if (ISNAN (b) || ISINF (b)) return ins (b, 0, 0, fl);
  x = fromd (b);
  if (cmp (x, mh) <= 0)
    {
      y = A3 (x, ONE); if (!y.m) { *fl |= F_DZ; return SGN | DINF; } if (y.s) { *fl |= F_IV; return WHY (0x18); }
      return tod (lgn (y, 0, 0, f), 0, fl);	/* (D in the float one too) */
    }
  y = A3 (x, ONE); if (!cmp (y, ONE)) { *fl |= g & F_IX; return b; }
  if (cmp (x, HALF) >= 0) return tod (lgn (y, 0, 0, f), sgl, fl);
  { X l = N3 (lgn (y, 0, 1, f).x, x); g = 0; r.x = divi (l, S3 (y, ONE), ZERO, f); }
  g = 0; { X l = N3 (lgn (y, 0, 1, f).x, x), d = S3 (y, ONE); g = 0; r.x = divi (l, d, ZERO, f); r.st = !!(g & F_IX); }
  *fl |= F_IX; return tod (r, sgl, fl);
}
D X_(log1p) (D a) { u32 f = 0; u64 r = xlog1p (W (a), 0, &f); return fin (r, f); }
F X_(log1pf) (D a)
{ u32 f = 0; u64 r = xlog1p (nar (a), 1, &f); if (!ISNAN (r) && !ISINF (r)) { u32 g = 0; R z; z.x = fromd (r); z.st = 0; r = tod (z, 1, &g); } return finf (r, f); }
/* POL (x, y): the angle of (x, y) */
F X_(atan2f) (D ay, D ax)
{
  u64 y = nar (ay), x = nar (ax), v; u32 f = 0; v = xpol (y, x, 1, &f); return finf (v, f);
}
/* a sum's answer is infinite or not a number: was it an error? op 1: a / b */
static u32 why (u64 r, u64 a, u64 b, int op)
{
  if (ISSN (a) || ISSN (b)) return F_IV;
  if (ISNAN (a) || ISNAN (b)) return 0;
  if (ISNAN (r)) return F_IV;
  if (ISINF (a) || ISINF (b)) return 0;
  return op && !(b << 1) ? F_DZ : F_OF;
}
/* and which one FPEmulator gives: the first that was one already, or one of its own. op 2: a * b */
static u64 which (u64 a, u64 b, int op)
{
  if (ISNAN (a)) return q (a);
  if (ISNAN (b)) return q (b);
  return op ? ((a ^ b) & SGN) | WHY (op == 2 ? (ISINF (a) ? 5 : 6) : ISINF (a) ? 8 : 7) : WHY (4);
}
static u64 up (F v) { u32 s = v >> 31, e = v >> 23 & 255, m = v & 0x7FFFFF; u64 b = (u64) s << 63; if (e == 255) return b | DINF | (u64) m << 29; if (e) return b | (u64) (e + 896) << 52 | (u64) m << 29; if (m) { int k = clz64 (m); b |= (u64) (63 - k - 149 + 1023) << 52 | (((u64) m << k) & ~SGN) >> 11; } return b; }
/* a small answer to a product (op 2) or a quotient (1): FPA calls it an underflow if it's rounded twice, first
   as if it weren't small, and loses more then. VFP decides before rounding; its own flag isn't used */
static u32 under (u64 a, u64 b, int op, int sgl)
{
  R r; u32 f = 0, g = 0; X x, y;
  if (ISNAN (a) || ISINF (a) || ISNAN (b) || ISINF (b)) return 0;
  x = fromd (a); y = fromd (b); if (!x.m || !y.m) return 0;
  r.x = op == 1 ? divi (x, y, ZERO, &g) : mul (x, y, ZERO, &g); r.st = !!(g & F_IX);
  tod (r, sgl, &f); return f & (F_UF | F_IX);
}
/* op: 0 a sum, 1 a / b, 2 a * b, 3 a double made a float (a), 4 one that's about to be */
D X_(__mwc_slowd) (D r, D a, D b, int op)
{
  u32 f = 0; u64 v = W (a);
  if (op >= 3) { if (ISSN (v)) f = F_IV; else narrow (v, &f); }
  else if ((W (r) >> 52 & 0x7FF) < 2) { if (op) f = under (v, W (b), op, 0); }
  else { f = why (W (r), v, W (b), op); if (ISNAN (W (r))) { u64 w = which (v, W (b), op); r = W (w); } }
  if (f) imp___mwc_fpraise (op == 4 ? f : f | 32); return r;	/* (32: VFP has noted it already) */
}
F X_(__mwc_slowf) (F r, F a, F b, int op) { u32 f = 0; if ((r << 1 >> 24) < 2) { if (op) f = under (up (a), up (b), op, 1); } else { f = why (up (r), up (a), up (b), op); if (ISNAN (up (r))) r = fbits (which (up (a), up (b), op)); } if (f) imp___mwc_fpraise (f | 32); return r; }
/* a * b + c, rounded once, and its flags */
static u64 xfma (u64 a, u64 b, u64 c, int sgl, u32 *fl)
{
  X x, y, z; R r; u64 h, l, m0, m1, m2, m3, ch, cl; int e, ec, s, d, st = 0; u32 k;
  x = fromd (a); y = fromd (b); z = fromd (c); s = x.s ^ y.s;
  if (!x.m || !y.m) { if (!z.m) return (u64) (s & z.s) << 63; r.x = z; r.st = 0; return tod (r, sgl, fl); }
  m0 = mul32 (x.m, y.m); m1 = mul32 (x.m >> 32, y.m); m2 = mul32 (x.m, y.m >> 32); m3 = mul32 (x.m >> 32, y.m >> 32);
  m1 += m0 >> 32; m2 += (u32) m1; h = m3 + (m1 >> 32) + (m2 >> 32); l = m2 << 32 | (u32) m0;
  e = x.e + y.e - 16383 + 1; if (!(h >> 63)) { h = h << 1 | l >> 63; l <<= 1; e--; }	/* h:l / 2^127 * 2^e */
  if (z.m)
    {
      ch = z.m; cl = 0; ec = z.e;
      if (ec > e || (ec == e && (ch > h || (ch == h && !l)))) { u64 t = h; h = ch; ch = t; t = l; l = cl; cl = t; d = ec; ec = e; e = d; d = s; s = z.s; z.s = d; }
      d = e - ec;			/* the smaller one down; one bit for a carry, the rest exact or sticky */
      h = h; if (d > 127) { st = 1; ch = cl = 0; }
      else if (d >= 64) { st = (d > 64 ? ch << (128 - d) : 0) != 0 || cl != 0; cl = d > 64 ? ch >> (d - 64) : ch; ch = 0; }
      else if (d) { st = (cl << (64 - d)) != 0; cl = cl >> d | ch << (64 - d); ch >>= d; }
      if (s == z.s)
	{
	  l += cl; k = l < cl; h += ch; { u32 k2 = h < ch; h += k; k2 |= h < k; if (k2) { st |= (u32) l & 1; l = l >> 1 | h << 63; h = h >> 1 | 1ull << 63; e++; } }
	}
      else
	{
	  if (st) { cl++; if (!cl) ch++; }
	  k = l < cl; l -= cl; h -= ch; h -= k;
	  if (!h && !l && !st) return 0;
	}
      if (!h) { h = l; l = 0; e -= 64; }
      if (h) { d = clz64 (h); if (d) { h = h << d | l >> (64 - d); l <<= d; e -= d; } }
    }
  r.x.m = h; r.x.e = e; r.x.s = s; r.st = st || l; return tod (r, sgl, fl);
}
D X_(fma) (D a_, D b_, D c_)
{
  u64 a = W (a_), b = W (b_), c = W (c_), r; u32 f = 0; int as = ISNAN (a) || ISINF (a), bs = ISNAN (b) || ISINF (b), cs = ISNAN (c) || ISINF (c);
  if (cs && !as && !bs && a << 1 && b << 1) return W (ISNAN (c) ? q (c) : c);	/* (CLib just gives c) */
  if (cs && ISNAN (c) && !ISSN (c) && !ISNAN (a) && !ISNAN (b)) return c_;
  if (ISSN (a) || ISSN (b) || ISSN (c)) return fin (q (ISNAN (a) ? a : ISNAN (b) ? b : c), F_IV);
  if (ISNAN (a) || ISNAN (b)) return W (q (ISNAN (a) ? a : b));
  if (ISNAN (c)) return W (q (c));
  if (as || bs) { u64 p = ((a ^ b) & SGN) | DINF; if (!(a << 1) || !(b << 1)) return fin (which (a, b, 2), F_IV); if (ISINF (c) && c != p) return fin (WHY (4), F_IV); return W (p); }
  if (cs) return c_;
  r = xfma (a, b, c, 0, &f); return fin (r, f);
}
F X_(fmaf) (D a_, D b_, D c_)
{
  u64 a = nar (a_), b = nar (b_), c = nar (c_), r; u32 f = 0; int as = ISNAN (a) || ISINF (a), bs = ISNAN (b) || ISINF (b);
  if ((ISINF (a) && !(b << 1)) || (ISINF (b) && !(a << 1))) return finf (which (a, b, 2), F_IV);
  if (ISNAN (a) || ISNAN (b)) return fbits (ISNAN (a) ? a : b);
  if (ISNAN (c)) return fbits (c);
  if (as || bs) { u64 p = ((a ^ b) & SGN) | DINF; if (ISINF (c) && c != p) return finf (WHY (4), F_IV); return fbits (p); }
  if (ISINF (c)) return fbits (c);
  r = xfma (a, b, c, 1, &f); return finf (r, f);
}
/* a compare with a NaN in it: 1 if it's one that minds (<, >), else only a signalling one */
int X_(__mwc_slowc) (D a, D b, int r, int op) { { int s = ISSN (W (a)) || ISSN (W (b)); if (op || s) imp___mwc_fpraise (s ? F_IV | 32 : F_IV); } return r; }
int X_(__mwc_slowcf) (F a, F b, int r, int op) { { int s = ISSN (up (a)) || ISSN (up (b)); if (op || s) imp___mwc_fpraise (s ? F_IV | 32 : F_IV); } return r; }
/* to a whole number: does it fit? lo, hi: its exponent; r goes back */
static int fits (u64 b, int uns)
{
  int e = (b >> 52 & 0x7FF) - 1023; u64 m = (b & 0xFFFFFFFFFFFFFull) | 1ull << 52;
  if (e < 0 && !(uns && b >> 63)) return 1;
  if (uns && !(b >> 63)) return e < 32;
  if (uns) { X lim = { 1ull << 63, 16383 + 31, 1 }; R r; u32 g = 0; r.x = add (fromd (b), lim, ZERO, &g); r.st = !!g; return tod (r, 0, &g) < 0xC1E0000000200000ull; }	/* above -1, rounded as the DDE's code does */
  if (e < 31) return 1;
  return e == 31 && b >> 63 && m >> 21 == 0x80000000ull;
}
static int none (u64 b, int r, int uns) { if (ISNAN (b)) return 0; return uns ? (b >> 63 ? 0 : -1) : b >> 63 ? (int) 0x80000000 : 0x7FFFFFFF; }	/* what's given if it doesn't stop */
int X_(__mwc_slowi) (D a, int r, int uns) { u64 b = W (a); if (!fits (b, uns)) { imp___mwc_fpraise (F_IV | 32); return none (b, r, uns); } return uns && b >> 63 ? 0 : r; }
int X_(__mwc_slowif) (F a, int r, int uns) { u64 b = up (a); if (!fits (b, uns)) { imp___mwc_fpraise (F_IV | 32); return none (b, r, uns); } return uns && b >> 63 ? 0 : r; }
static int fitll (u64 b, int uns) { int e = (b >> 52 & 0x7FF) - 1023; if (e < 0) return 1; if (uns) return !(b >> 63) && e < 64; return e < 63 || b == 0xC3E0000000000000ull; }
void X_(__mwc_slowll) (D a, int uns) { if (!fitll (W (a), uns)) imp___mwc_fpraise (F_IV | 128); }	/* (CLib notes it before it stops) */
/* printf's and scanf's decimal (c.mwcfpprint, c.mwcscanf). p[3] ends the digits: FPA gives no more */
void X_(__mwc_stfp) (D a, u32 *p)
{
  u64 b = W (a);
  if (ISSN (b)) imp___mwc_fpraise (F_IV);
  p[0] = (u32) (b >> 63) << 31; p[1] = p[2] = 0; p[3] = -48;
  if (ISNAN (b) || ISINF (b)) p[0] |= 0x0FFFF000; else if (b << 1 && to_packed (b, p)) imp___mwc_fpraise (F_IX);
}
D X_(__mwc_dtod) (const char *s, int n, int x, int *range) { return W (from_digits (s, n, x, range)); }

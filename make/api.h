/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* CLib's functions round those: exp, log..., as its cl_body has them. Doubles are bit patterns. */
#define DINF 0x7FF0000000000000ull
#define DNAN 0x7FF8000000000000ull
#define WHY(n) (DNAN | (u64) (n) << 29)	/* the NaN that FPEmulator makes, with its number for the reason */
#define DHUGE 0x7FEFFFFFFFFFFFFFull
#define SGN (1ull << 63)
enum { E_NONE, E_DOM = 1, E_RANGE = 2 };
#define ISNAN(b) (((b) << 1) > 0xFFE0000000000000ull)
#define ISSN(b) (ISNAN (b) && !((b) >> 51 & 1))
#define ISINF(b) (((b) << 1) == 0xFFE0000000000000ull)
static u64 q (u64 b) { return b | 0x0008000000000000ull; }
static X fromd (u64 b) { X x; int e = (b >> 52) & 0x7FF, k; u64 m = b << 11; x.s = b >> 63; if (e) { x.m = m | SGN; x.e = e - 1023 + 16383; return x; } m &= ~SGN; if (!m) { x.m = 0; x.e = 0; return x; } k = clz64 (m); x.m = m << k; x.e = 16383 - 1022 - k; return x; }
/* to double (nearest) or float in a double. *f: overflow, underflow, inexact */
static u64 tod (R a, int sgl, u32 *f)
{
  int p = sgl ? 24 : 53, sh = 64 - p, emin = sgl ? -126 : -1022, emax = sgl ? 127 : 1023; s32 e = a.x.e - 16383; u64 m = a.x.m, r, sg = (u64) a.x.s << 63; int st = a.st, tiny = 0;
  if (!m) return sg;
  if (e < emin) { int d = emin - e;
    { u64 v = m >> sh, z = m << p; int c = 0; if ((z >> 63) && ((z << 1) || st || (v & 1))) v++; tiny = d >= p + 1 || (v & ((1ull << d) - 1)) != 0; (void) c; }	/* its underflow: what was rounded first loses bits now */ if (d > 64) { st = 1; m = 0; } else if (d == 64) { st |= (m << 1) != 0; r = m >> 63; m = 0; if (r) { st = 1; } } else { st |= (m << (64 - d)) != 0; m >>= d; } e = emin; }
  r = m << p; m >>= sh;
  if (tiny) *f |= F_UF;
  if (r || st) { *f |= F_IX; if ((r >> 63) && ((r << 1) || st || (m & 1))) m++; }
  if (m >> p) { m >>= 1; e++; }
  if (e > emax) { *f |= F_OF | F_IX; return sg | DINF; }
  if (!m) return sg;
  m <<= 53 - p;
  { int k = clz64 (m) - 11; if (k > 0) { m <<= k; e -= k; } else k = 0; if (e < -1022) { m >>= -1022 - e; return sg | m; } }
  return sg | ((u64) (e + 1023) << 52) | (m & 0xFFFFFFFFFFFFFull);
}
/* the instructions, D (or S): NaNs quietened */
static u64 c_exp (u64 b, int *er)
{
  u32 f = 0, g = 0; u64 r; X x; *er = 0;
  if (ISSN (b)) { *er = E_RANGE; return DHUGE; }
  if (ISNAN (b)) return q (b);
  if (ISINF (b)) return b >> 63 ? 0 : DINF;
  x = fromd (b); if (!x.m) return 0x3FF0000000000000ull;
  r = tod (expx (x, &g), 0, &f);
  if (f & F_UF) *er = E_RANGE; else if (f & F_OF) { *er = E_RANGE; r = DHUGE; }
  return r;
}
static u64 c_log (u64 b, int ten, int *er, u32 *fl)
{
  u32 f = 0; *er = 0;
  if (ISNAN (b)) return q (b);
  if (!(b << 1)) { *er = E_RANGE; return SGN | DHUGE; }
  if (b >> 63) { *er = E_DOM; return SGN | DHUGE; }
  if (ISINF (b)) return b;
  return tod (lgn (fromd (b), ten, 0, &f), 0, fl);
}
static u64 c_sin (u64 b, int c, int *er)
{
  u32 f = 0; R a; *er = 0;
  if (ISSN (b)) { *er = E_DOM; return SGN | DHUGE; }
  if (ISNAN (b)) return q (b);
  if (!(b << 1)) return c ? 0x3FF0000000000000ull : b;
  if (ISINF (b) || !sincos (fromd (b), c, &a, &f)) { *er = E_DOM; return SGN | DHUGE; }
  return tod (a, 0, &f);
}
static u64 c_tan (u64 b, int *er)
{
  u32 f = 0; R a; *er = 0;
  if (ISSN (b)) { *er = E_DOM; return SGN | DHUGE; }
  if (ISNAN (b)) return q (b);
  if (!(b << 1)) return b;
  if (ISINF (b) || !tanx (fromd (b), &a, &f)) { *er = E_DOM; return SGN | DHUGE; }
  return tod (a, 0, &f);
}
static u64 c_asin (u64 b, int c, int *er)
{
  u32 f = 0; R a; *er = 0;
  if (ISSN (b)) { *er = E_DOM; return SGN | DHUGE; }
  if (ISNAN (b)) return q (b);
  if (!c && !(b << 1)) return b;
  if (ISINF (b) || !asnacs (fromd (b), c, &a, &f)) { *er = E_DOM; return SGN | DHUGE; }
  return tod (a, 0, &f);
}
static u64 c_atan (u64 b, u32 *fl)
{
  u32 f = 0;
  if (ISNAN (b)) return q (b);
  if (!(b << 1)) return b;
  return tod (atn (fromd (b), ISINF (b), &f), 0, fl);
}
/* POW: *f gets its flags too */
static u64 i_pow (u64 a, u64 b, int sgl, u32 *f)
{
  u32 g = 0; X x, y; int odd = 0, isint, e; R r;
  if (ISSN (a) || ISSN (b)) { *f |= F_IV; return q (ISNAN (a) ? a : b); }
  if (ISNAN (a)) return q (a);
  if (ISNAN (b)) return q (b);
  y = fromd (b); e = y.e - 16383; isint = !ISINF (b) && (!y.m || e >= 63 || (e >= 0 && !(y.m << e << 1))); odd = isint && y.m && e >= 0 && e <= 63 && ((y.m >> (63 - e)) & 1);
  if (isint && !y.m) return 0x3FF0000000000000ull;
  odd &= a >> 63;
  if (!(a << 1)) { if (b >> 63) { *f |= F_DZ; return (u64) odd << 63 | DINF; } return isint ? (u64) odd << 63 : a; }
  if ((a >> 63) && !isint) { *f |= F_IV; return WHY (0x19); }
  x = fromd (a & ~SGN);
  if (!ISINF (a) && !cmp (x, ONE)) { if (ISINF (b)) { *f |= F_IV; return WHY (a >> 63 ? 0x19 : 0x1B); } return (u64) odd << 63 | 0x3FF0000000000000ull; }
  if (odd && (!ISINF (a) || y.e < 16383 + 16)) *f |= F_IX;		/* (its sign changed: FPEmulator says so, even if it's exact) */
  if (ISINF (a) || ISINF (b))
    {
      int big = ISINF (a) ? !(b >> 63) : (cmp (x, ONE) > 0) == !(b >> 63);
      if (ISINF (a) && big && isint && y.e < 16383 + 16) *f |= F_OF;	/* multiplied out: it's an overflow */
      if (!big && ISINF (b) && (u32) (a << 11)) *f |= F_UF;	/* it returns with a's low word still there, which underflows */
      return (u64) odd << 63 | (big ? DINF : 0);
    }
  r = powx (x, y, &g); r.x.s = odd; return tod (r, sgl, f);
}
static u64 c_pow (u64 a, u64 b, int *er)
{
  u32 f = 0; u64 v; *er = 0;
  if (ISNAN (a)) f = F_IV;	/* its CMFE is an invalid operation */
  else if (!(a << 1)) { if (!(b << 1)) return 0x3FF0000000000000ull; if (!(b >> 63) && !ISNAN (b)) return a; f = F_IV; }
  if (!f) v = i_pow (a, b, 0, &f);
  if (f & (F_IV | F_DZ)) { *er = E_DOM; return SGN | DHUGE; }
  if (f & F_UF) *er = E_RANGE; else if (f & F_OF) { *er = E_RANGE; v = DHUGE; }
  return v;
}

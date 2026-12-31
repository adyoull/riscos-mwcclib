/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* FPA's extended precision (64-bit mantissa) in whole numbers. No infinities or NaNs here:
   the callers deal with those. m has its top bit set, or is 0 for zero. */
typedef unsigned int u32; typedef unsigned long long u64; typedef long long s64; typedef int s32;
typedef struct { u64 m; s32 e; u32 s; } X;	/* m / 2^63 * 2^(e - 16383), s 1 if negative */
enum { NEAR, ZERO, MINUS };
enum { F_IX = 16, F_UF = 8, F_OF = 4, F_DZ = 2, F_IV = 1 };	/* as in the FPSR */
#define K(se,hi,lo) { ((u64) 0x##hi##u << 32) | 0x##lo##u, (0x##se##u) & 0x7FFF, (0x##se##u) >> 31 }
#define inl static inline __attribute__((always_inline))
#ifdef __arm__
inl int clz64 (u64 v) { u32 h = v >> 32; int n = 0; if (!h) { h = v; n = 32; }	/* no CLZ on ARMv4 */
  if (!(h >> 16)) { n += 16; h <<= 16; } if (!(h >> 24)) { n += 8; h <<= 8; } if (!(h >> 28)) { n += 4; h <<= 4; } if (!(h >> 30)) { n += 2; h <<= 2; } return n + !(h >> 31); }
#else
#define clz64 __builtin_clzll
#endif
inl u64 mul32 (u32 a, u32 b) { return (u64) a * b; }

/* m and the bits below it (their top bit is the next one; any other bit set: more) */
static X pack (u32 s, s32 e, u64 m, u64 r, int rm, u32 *f)
{
  X x;
  if (r)
    {
      *f |= F_IX;
      if (rm == NEAR ? (r >> 63) && ((r << 1) || (m & 1)) : rm == MINUS && s) if (!++m) { m = 1ull << 63; e++; }
    }
  if (e > 32766) *f |= F_OF; else if (e < 0) *f |= F_UF;
  x.m = m; x.e = e; x.s = s; return x;
}
static X mul (X a, X b, int rm, u32 *f)
{
  u32 ah = a.m >> 32, al = a.m, bh = b.m >> 32, bl = b.m; u64 ll, lh, hl, hh, t, lo; s32 e; X z;
  if (!a.m || !b.m) { z.m = 0; z.e = 0; z.s = a.s ^ b.s; return z; }
  ll = mul32 (al, bl); lh = mul32 (al, bh); hl = mul32 (ah, bl); hh = mul32 (ah, bh);
  t = (ll >> 32) + (u32) lh + (u32) hl; lo = (t << 32) | (u32) ll; hh += (lh >> 32) + (hl >> 32) + (t >> 32);
  e = a.e + b.e - 16382;
  if (!(hh >> 63)) { hh = (hh << 1) | (lo >> 63); lo <<= 1; e--; }
  return pack (a.s ^ b.s, e, hh, lo, rm, f);
}
static X add (X a, X b, int rm, u32 *f)
{
  u64 r = 0, m; s32 d; X t;
  if (!a.m) { if (!b.m && a.s != b.s) b.s = rm == MINUS; return b; }
  if (!b.m) return a;
  if (a.e < b.e || (a.e == b.e && a.m < b.m)) { t = a; a = b; b = t; }
  d = a.e - b.e;
  if (d > 127) { r = 1; b.m = 0; }
  else if (d >= 64) { r = d == 64 ? b.m : (b.m >> (d - 64)) | ((b.m << (128 - d)) != 0); b.m = 0; }
  else if (d) { r = b.m << (64 - d); b.m >>= d; }
  if (a.s == b.s)
    {
      m = a.m + b.m;
      if (m < a.m) { r = (r >> 1) | (r & 1) | (m << 63); m = (m >> 1) | (1ull << 63); a.e++; }
    }
  else
    {
      m = a.m - b.m - (r != 0); r = -r;
      if (!m && !r) { a.m = 0; a.e = 0; a.s = rm == MINUS; return a; }
      if (!(m >> 63))
	{
	  if (!m) { m = r; r = 0; a.e -= 64; }
	  d = clz64 (m); if (d) { m = (m << d) | (r >> (64 - d)); r <<= d; a.e -= d; }
	}
    }
  return pack (a.s, a.e, m, r, rm, f);
}
inl X neg (X a) { a.s ^= 1; return a; }
inl X sub (X a, X b, int rm, u32 *f) { return add (a, neg (b), rm, f); }
/* 64 more bits of n / d, n < d, a bit at a time: remainder left in *r */
static u64 divbits (u64 n, u64 d, u64 *r)
{
  u32 dh = d >> 32, dl = d, i, q, w[2];	/* two 32-bit digits, each guessed and put right */
  for (i = 0; i < 2; i++)
    {
      u64 p, lo; u32 nh = n >> 32; int k; u32 rem;
      if (nh >= dh) q = 0xFFFFFFFFu;
      else
	{
	  rem = nh; u32 low = n;	/* (rem:low) / dh, 32 steps */
	  for (q = 0, k = 0; k < 32; k++)
	    { u32 c = rem >> 31; rem = (rem << 1) | (low >> 31); low <<= 1; q <<= 1; if (c || rem >= dh) { rem -= dh; q |= 1; } }
	}
      /* n * 2^32 - q * d, mod 2^96: the top word says whether q was too big */
      p = mul32 (q, dl); lo = mul32 (q, dh) + (p >> 32);
      { u32 z0 = -(u32) p, b = (u32) p != 0; u64 z1 = n - lo - b; u32 top = 0; if (n < lo || n - lo < b) top = 0xFFFFFFFFu;
	/* n < d <= 2^64, so the true remainder is in (-2d, d) */
	u64 y = (z1 << 32) | z0; u32 h = (z1 >> 32); if (top) h = z1 >> 32;
	while (h) { u64 y2 = y + d; if (y2 < y) h++; y = y2; q--; }
	n = y; }
      w[i] = q;
    }
  *r = n; return ((u64) w[0] << 32) | w[1];
}
static X divi (X a, X b, int rm, u32 *f)
{
  u64 q, r, n; s32 e; X z; u64 rest;
  if (!a.m) { a.s ^= b.s; return a; }
  e = a.e - b.e + 16383; n = a.m;
  if (n >= b.m) { /* 1 <= quotient < 2 */
    n -= b.m; q = divbits (n, b.m, &r); rest = (q << 63); q = (q >> 1) | (1ull << 63);
    rest |= r != 0; }
  else { q = divbits (n, b.m, &r); e--;	/* 1/2 < quotient < 1: 64 bits, top one set */
    /* next bit and the rest */
    rest = 0; if (r) { u32 c = r >> 63; u64 t = r << 1; if (c || t >= b.m) { rest = 1ull << 63; t -= b.m; } if (t) rest |= 1; } }
  z = pack (a.s ^ b.s, e, q, rest, rm, f); return z;
}
static X sqrtx (X a, int rm, u32 *f)
{
  u64 hi = a.m, lo = 0, r = 0, m, l; u32 i, s1 = 0, q = 0, rem, low; s32 e = a.e - 16383; s64 h;
  if (!hi) return a;
  if (e & 1) e--; else { lo = hi << 63; hi >>= 1; }
  /* the top 32 bits of the root, from hi, a bit at a time: hi = s1 * s1 + r */
  for (i = 0; i < 32; i++)
    {
      u64 t = ((u64) s1 << 2) | 1;
      r = (r << 2) | (hi >> 62); hi <<= 2; s1 <<= 1;
      if (r >= t) { r -= t; s1 |= 1; }
    }
  /* the other 32: (r:lo's top word) / (2 * s1), at most 2 too big */
  rem = r >> 1;
  if (rem >= s1) q = 0xFFFFFFFFu;
  else
    for (low = (u32) r << 31 | (u32) (lo >> 32) >> 1, i = 0; i < 32; i++)
      { u32 c = rem >> 31; rem = (rem << 1) | (low >> 31); low <<= 1; q <<= 1; if (c || rem >= s1) { rem -= s1; q |= 1; } }
  /* what's left: h:l = r:lo - 2 * s1 * q * 2^32 - q * q */
  m = mul32 (s1, q); l = lo - (m << 33); h = (s64) (r - (m >> 31) - (lo < m << 33));
  m = mul32 (q, q); h -= l < m; l -= m;
  m = ((u64) s1 << 32) | q;
  while (h < 0) { u64 t; m--; t = (m << 1) | 1; l += t; h += (s64) (m >> 63) + (l < t); }
  return pack (0, e / 2 + 16383, m, h || l > m ? (1ull << 63) | 1 : l != 0, rm, f);
}
static int cmp (X a, X b)	/* -1, 0, 1 */
{
  int k;
  if (!a.m && !b.m) return 0;
  if (!a.m) return b.s ? 1 : -1;
  if (!b.m || a.s != b.s) return a.s ? -1 : 1;
  k = a.e != b.e ? (a.e > b.e ? 1 : -1) : a.m != b.m ? (a.m > b.m ? 1 : -1) : 0;
  return a.s ? -k : k;
}
static X flt (s32 n) { X x; u64 v = n < 0 ? -(u64) (s64) n : (u64) n; int k; x.s = n < 0; if (!v) { x.m = 0; x.e = 0; return x; } k = clz64 (v); x.m = v << k; x.e = 16383 + 63 - k; return x; }
/* FIX, to nearest. *f gets F_IV if it doesn't fit */
static s32 fix (X x, u32 *f)
{
  u64 v, r; int k = 16383 + 63 - x.e;	/* right shift */
  if (!x.m) return 0;
  if (k < 32) { if (k < 0 || x.m >> k > 0x7FFFFFFFull + 2) { *f |= F_IV; return x.s ? (s32) 0x80000000 : 0x7FFFFFFF; } }
  if (k > 64) { *f |= F_IX; return 0; }
  if (k == 64) { v = 0; r = x.m; } else { v = x.m >> k; r = k ? x.m << (64 - k) : 0; }
  if (r) { *f |= F_IX; if ((r >> 63) && ((r << 1) || (v & 1))) v++; }
  if (v > 0x7FFFFFFFull + x.s) { *f |= F_IV; return x.s ? (s32) 0x80000000 : 0x7FFFFFFF; }
  return x.s ? -(s32) v : (s32) v;
}

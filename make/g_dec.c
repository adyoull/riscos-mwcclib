/* Copyright (c) 2026 Andrew Youll. MIT licence. Binary to and from decimal for printf and
   scanf, in place of FPA's STFP and LDFP, in whole numbers (so exact). The packed form is
   FPA's: sign, exponent sign, 4 exponent digits, 19 digits, point after the first. */
#include <stdint.h>
/* No VFP and nothing newer than ARMv4 in here: every machine uses it. A double is passed
   as in shim.h, high word first, so D's low half is the high word. */
typedef uint64_t D;
#define X(n) __attribute__ ((used, noinline, visibility ("default"), section (".text.X_" #n))) X_##n
#define SWAP(a) ((D) (uint32_t) (a) << 32 | (uint32_t) ((a) >> 32))
static int clz (uint32_t x) { int n = 0; if (!(x >> 16)) n = 16, x <<= 16; if (!(x >> 24)) n += 8, x <<= 8; if (!(x >> 28)) n += 4, x <<= 4; if (!(x >> 30)) n += 2, x <<= 2; return n + !(x >> 31); }
static int clz64 (uint64_t x) { return x >> 32 ? clz ((uint32_t) (x >> 32)) : 32 + clz ((uint32_t) x); }
#define W 40				/* 32-bit words, lowest first: 1280 bits */
static void mulw (uint32_t *b, int *n, uint32_t m)
{ uint64_t c = 0; int i; for (i = 0; i < *n; i++) { c += (uint64_t) b[i] * m; b[i] = (uint32_t) c; c >>= 32; } if (c) b[(*n)++] = (uint32_t) c; }
static void mul10 (uint32_t *b, int *n, int p) { for (; p >= 9; p -= 9) mulw (b, n, 1000000000); for (; p > 0; p--) mulw (b, n, 10); }
static void shl (uint32_t *b, int *n, int s)
{ int w = s >> 5, i; s &= 31; if (!*n) return;
  for (i = *n - 1; i >= 0; i--) b[i + w] = b[i]; for (i = 0; i < w; i++) b[i] = 0; *n += w;
  if (s) { uint32_t c = 0, t; for (i = w; i < *n; i++) { t = b[i]; b[i] = t << s | c; c = t >> (32 - s); } if (c) b[(*n)++] = c; } }
static int cmp (const uint32_t *a, int n, const uint32_t *b, int m)
{ int i; if (n != m) return n < m ? -1 : 1; for (i = n - 1; i >= 0; i--) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1; return 0; }
static void sub (uint32_t *a, int *n, const uint32_t *b, int m)
{ uint32_t c = 0; int i; for (i = 0; i < *n; i++) { uint64_t t = (uint64_t) a[i] - (i < m ? b[i] : 0) - c; a[i] = (uint32_t) t; c = (uint32_t) (t >> 32) & 1; } while (*n && !a[*n - 1]) --*n; }

/* 19 digits, cut, not rounded, and p[3] the 20th. If anything was cut off after a 20th digit
   of 0 or 5 that goes up by one, so that rounding to any fewer digits is always right */
void X(__mwc_stfp) (D a, uint32_t *p)
{
  uint64_t bits = SWAP (a), m; int e, n, dn, x, i, dig[20]; uint32_t num[W], den[W];
  m = bits & 0xFFFFFFFFFFFFFull; e = (int) (bits >> 52 & 0x7FF);
  p[0] = (uint32_t) (bits >> 63) << 31; p[1] = p[2] = p[3] = 0;
  if (e == 0x7FF) { p[0] |= 0x0FFFF000; return; }
  if (e) m |= 1ull << 52; else e = 1;
  if (!m) return;
  e -= 1075;
  num[0] = (uint32_t) m; num[1] = (uint32_t) (m >> 32); n = num[1] ? 2 : 1; den[0] = 1; dn = 1;
  x = (int) ((e + 63 - clz (num[n - 1]) - (n == 1 ? 32 : 0)) * 1233 >> 12);	/* about log10 */
  if (e > 0) shl (num, &n, e); else shl (den, &dn, -e);
  if (x > 0) mul10 (den, &dn, x); else mul10 (num, &n, -x);
  while (cmp (num, n, den, dn) < 0) { mulw (num, &n, 10); x--; }
  for (;;) { uint32_t t[W]; int tn = dn; for (i = 0; i < dn; i++) t[i] = den[i]; mulw (t, &tn, 10); if (cmp (num, n, t, tn) < 0) break; for (i = 0; i < tn; i++) den[i] = t[i]; dn = tn; x++; }
  for (i = 0; i < 20; i++) { int q = 0; while (cmp (num, n, den, dn) >= 0) { sub (num, &n, den, dn); q++; } dig[i] = q; mulw (num, &n, 10); while (n && !num[n - 1]) n--; }
  if (n && (dig[19] == 0 || dig[19] == 5)) dig[19]++;
  p[3] = dig[19];
  if (x < 0) { p[0] |= 0x40000000; x = -x; }
  p[0] |= (x / 100 % 10) << 20 | (x / 10 % 10) << 16 | (x % 10) << 12;
  for (i = 0; i < 3; i++) p[0] |= dig[i] << (8 - 4 * i);
  for (i = 0; i < 8; i++) { p[1] |= (uint32_t) dig[3 + i] << (28 - 4 * i); p[2] |= (uint32_t) dig[11 + i] << (28 - 4 * i); }
}
/* 0.d1d2d3... * 10^x (n digits as characters, the first and last not '0'; up to 800) to the
   nearest double, or if *range is 1 to the nearest float (as a double).
   *range after: 1 too big, 2 too small to be exact */
#define V 136
#define INF ((D) 0x7FF00000)
D X(__mwc_dtod) (const char *s, int n10, int x, int *range)
{
  uint32_t num[V], den[V]; int n = 0, dn = 1, i, e, sticky, lz, be, drop, single = *range, mb = single ? 24 : 53, emin = single ? -126 : -1022;
  uint64_t q, k, half, rest;
  *range = 0;
  if (n10 <= 0) return 0;
  if (x > 310) { *range = 1; return INF; }
  if (x < -330) { *range = 2; return 0; }
  x -= n10;				/* now a whole number * 10^x */
  for (i = 0; i < n10; )
    {
      uint32_t c = 0, p = 1; uint64_t t; int j;
      for (; i < n10 && p < 1000000000; i++) { c = c * 10 + (uint32_t) (s[i] - '0'); p *= 10; }
      for (t = c, j = 0; j < n; j++) { t += (uint64_t) num[j] * p; num[j] = (uint32_t) t; t >>= 32; }
      if (t) num[n++] = (uint32_t) t;
    }
  den[0] = 1; if (x > 0) mul10 (num, &n, x); else mul10 (den, &dn, -x);
  /* make 2^63 <= num/den < 2^64, then 64 bits of quotient by long division */
  e = (32 * n - clz (num[n - 1])) - (32 * dn - clz (den[dn - 1])) - 64;
  if (e < 0) shl (num, &n, -e); else shl (den, &dn, e);
  shl (den, &dn, 64);
  if (cmp (num, n, den, dn) >= 0) e++; else mulw (num, &n, 2);
  for (q = 0, i = 63; i >= 0; i--)
    {
      q <<= 1; if (cmp (num, n, den, dn) >= 0) { sub (num, &n, den, dn); q |= 1; }
      if (i) mulw (num, &n, 2);
    }
  sticky = n != 0;
  lz = clz64 (q); q <<= lz; e -= lz; be = e + 63;	/* q * 2^e; its top bit is 2^be */
  drop = 64 - mb; if (be < emin) drop += emin - be;
  if (drop > 64) { *range = 2; return 0; }
  k = drop == 64 ? 0 : q >> drop; half = 1ull << (drop - 1); rest = q & ((half << 1) - 1);
  if (be < emin && (rest || sticky)) *range = 2;
  if (rest > half || (rest == half && (sticky || (k & 1)))) k++;
  if (!k) return 0;
  if (!single && be < emin) return SWAP (k);
  /* k * 2^(e + drop), k at most 2^53 */
  lz = clz64 (k); be = e + drop + 63 - lz; k <<= lz - 10; k >>= 1;
  if (be > (single ? 127 : 1023)) { *range = 1; return INF; }
  k = (k & 0xFFFFFFFFFFFFFull) | (uint64_t) (be + 1023) << 52;
  return SWAP (k);
}

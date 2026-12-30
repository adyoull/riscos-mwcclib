/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* ext.h against the PC's own 80-bit unit */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fenv.h>
#include "../ext.h"
#pragma STDC FENV_ACCESS ON
static u64 seed = 88172645463325252ull; static u64 rnd (void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed; }
static long double to (X x) { long double l = 0; unsigned short se = x.m ? x.e | x.s << 15 : x.s << 15; memcpy (&l, &x.m, 8); memcpy ((char *) &l + 8, &se, 2); return l; }
static X any (void) { X x; x.m = rnd (); switch (rnd () % 5) { case 0: x.m &= ~0ull << (rnd () % 63); break; case 1: x.m |= (1ull << (rnd () % 63)) - 1; break; } x.m |= 1ull << 63; x.e = 16383 + (int) (rnd () % 140) - 70; x.s = rnd () & 1; if (rnd () % 200 == 0) { x.m = 0; x.e = 0; } return x; }
static int same (long double a, X b) { long double t = to (b); return !memcmp (&a, &t, 10); }
int main (void)
{
  static const int rm[3] = { FE_TONEAREST, FE_TOWARDZERO, FE_DOWNWARD }; long bad[7] = { 0 }; long i; int k; u32 f; volatile long double a, b, r;
  for (i = 0; i < 20000000; i++)
    {
      X x = any (), y = any (); if ((i & 1) && x.m) { y.e = x.e + (int) (rnd () % 5) - 2; if (rnd () % 3 == 0) y.m = x.m + (rnd () % 7) - 3; if (!(y.m >> 63)) y.m = 0, y.e = 0; if (!y.m) y.e = 0; }
      k = rnd () % 3; a = to (x); b = to (y); fesetround (rm[k]);
#define T(n,op,g) { feclearexcept (FE_ALL_EXCEPT); r = op; int ix = !!fetestexcept (FE_INEXACT); f = 0; X z = g; if (!same (r, z) || ix != !!(f & F_IX)) { if (!bad[n]++) printf ("%d: %La %La mode %d: %La, not %La (%d %d)\n", n, a, b, k, r, to (z), ix, f); } }
      T (0, a + b, add (x, y, k, &f)) T (1, a - b, sub (x, y, k, &f)) T (2, a * b, mul (x, y, k, &f))
      if (y.m) T (3, a / b, divi (x, y, k, &f))
      { X p = x; p.s = 0; a = to (p); T (4, sqrtl (a), sqrtx (p, k, &f)) a = to (x); }
      { fesetround (FE_TONEAREST); long long v = llrintl (a); f = 0; s32 g = fix (x, &f); if (fabsl (a) < 2e9 && v != g) bad[5]++; }
      { long double q = a, w = b; int c = q < w ? -1 : q > w; if (cmp (x, y) != c) bad[6]++; }
      fesetround (FE_TONEAREST);
    }
  for (k = 0; k < 7; k++) printf ("%s %ld wrong\n", (const char *[]) { "add", "sub", "mul", "div", "sqrt", "fix", "cmp" }[k], bad[k]); return 0;
}

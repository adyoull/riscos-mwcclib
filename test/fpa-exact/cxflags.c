/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* The error flags and errno that each complex function leaves: cxflags FILE. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#include <fenv.h>
#include <time.h>
#include <errno.h>
#define N 1500					/* questions for each function, ordinary ones, then as many over its whole range */
typedef unsigned int word;
#ifdef __riscos
#define HI 0					/* a double's high word comes first */
#else
#define HI 1
#endif
typedef union { word w[2]; double d; } D;
typedef union { word w; float f; } F;

static word seed;
static word rnd (void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }

static double pick (int lo, int hi, int neg)	/* +-1.m x 2^e, made from bits */
{
  D x; int e = lo + (int) (rnd () % (word) (hi - lo + 1)); word h = rnd () >> 12, l = rnd (), s = neg ? rnd () & 0x80000000u : 0;
  if (e < -1022)
    {
      int k = -1022 - e;			/* 1 to 52 places down */
      h |= 0x100000;
      if (k >= 32) { l = h >> (k - 32); h = 0; } else { l = l >> k | h << (32 - k); h >>= k; }
      e = -1023;
    }
  x.w[HI] = s | (word) (e + 1023) << 20 | h; x.w[!HI] = l;
  return x.d;
}
static float pickf (int lo, int hi, int neg)
{
  F x; int e; word m, s;
  if (lo < -149) lo = -149;
  if (hi > 127) hi = 127;
  e = lo + (int) (rnd () % (word) (hi - lo + 1)); m = rnd () >> 9; s = neg ? rnd () & 0x80000000u : 0;
  if (e < -126) { m = (m | 0x800000) >> (-126 - e); e = -127; }
  x.w = s | (word) (e + 127) << 23 | m;
  return x.f;
}

/* the edges: 0, the smallest subnormal, the largest, the smallest normal, a bit under 1, 1, a bit over 1, 0.5, 1.5, 2, 2.5, 3,
   2^52 + 0.5's neighbour, 2^53, 710, 1e300 or so, the largest number, infinity, NaN; and the negatives of all but NaN */
static const word edge[19][2] = {{0,0},{0,1},{0xFFFFF,0xFFFFFFFFu},{0x100000,0},{0x3FEFFFFF,0xFFFFFFFFu},{0x3FF00000,0},{0x3FF00000,1},
  {0x3FE00000,0},{0x3FF80000,0},{0x40000000,0},{0x40040000,0},{0x40080000,0},{0x43300000,1},{0x43400000,0},{0x40863000,0},{0x7E37E43C,0x8800759Cu},
  {0x7FEFFFFF,0xFFFFFFFFu},{0x7FF00000,0},{0x7FF80000,0}};
static const word edgef[19] = {0,1,0x7FFFFF,0x800000,0x3F7FFFFF,0x3F800000,0x3F800001,0x3F000000,0x3FC00000,0x40000000,0x40200000,0x40400000,
  0x4B000001,0x4B800000,0x42B40000,0x7E967699,0x7F7FFFFF,0x7F800000,0x7FC00000};
static double edged (int i) { D x; int k = i % 19; x.w[HI] = edge[k][0] | (i >= 19 ? 0x80000000u : 0); x.w[!HI] = edge[k][1]; return x.d; }
static float edged_f (int i) { F x; x.w = edgef[i % 19] | (i >= 19 ? 0x80000000u : 0); return x.f; }
#define EDGES 37				/* (NaN once) */

static FILE *out;
static void put (double d) { D x; word w[2]; x.d = d; w[0] = x.w[HI]; w[1] = x.w[!HI]; fwrite (w, 4, 2, out); }
static void putf (float f) { F x; x.f = f; fwrite (&x.w, 4, 1, out); }
#ifdef __riscos
#define ask(x)
#define askf(x)
#else
#define ask(x) put (x)
#define askf(x) putf (x)
#endif


static void rec (void) { word w[2]; w[0] = fetestexcept (FE_ALL_EXCEPT); w[1] = errno; fwrite (w, 4, 2, out); }
#define CLR { feclearexcept (FE_ALL_EXCEPT); errno = 0; }
static void putc2 (double complex z) { put (creal (z)); put (cimag (z)); }
static void putcf (float complex z) { putf (crealf (z)); putf (cimagf (z)); }
static double vd (int i, int whole) { return i & 7 ? pick (whole ? -1074 : -6, whole ? 1023 : 6, 1) : edged ((int) (rnd () % 37)); }
static float vf (int i, int whole) { return i & 7 ? pickf (whole ? -149 : -6, whole ? 127 : 6, 1) : edged_f ((int) (rnd () % 37)); }
int main (int argc, char **argv)
{
  int i, w, k = 0; fenv_t env; float r; union { float f; word w; } u;
  if (argc < 2 || (out = fopen (argv[1], "wb")) == NULL) return 1;
  feholdexcept (&env); seed = 2463534242u;
#define X(fn) for (i = 0; i < 2 * N; i++) { double a = vd (i, i >= N), b = vd (i + 3, i >= N); double complex z = CMPLX (a, b); ask (a); ask (b); { double complex t; CLR t = fn (z); rec (); if (t != t) k++; } } \
  for (i = 0; i < 2 * N; i++) { float a = vf (i, i >= N), b = vf (i + 3, i >= N); float complex z = CMPLXF (a, b); askf (a); askf (b); { float complex t; CLR t = fn##f (z); rec (); if (t != t) k++; } }
  X (cacos)
  X (casin)
  X (catan)
  X (ccos)
  X (csin)
  X (ctan)
  X (cacosh)
  X (casinh)
  X (catanh)
  X (ccosh)
  X (csinh)
  X (ctanh)
  X (cexp)
  X (clog)
  X (csqrt)
#undef X
#define X(op) for (i = 0; i < 2 * N; i++) { double a = vd (i, i >= N), b = vd (i + 3, i >= N), c = vd (i + 5, i >= N), d = vd (i + 6, i >= N); double complex z = CMPLX (a, b), y = CMPLX (c, d); ask (a); ask (b); ask (c); ask (d); { double complex t; CLR t = op; rec (); if (t != t) k++; } } \
  for (i = 0; i < 2 * N; i++) { float a = vf (i, i >= N), b = vf (i + 3, i >= N), c = vf (i + 5, i >= N), d = vf (i + 6, i >= N); float complex z = CMPLXF (a, b), y = CMPLXF (c, d); askf (a); askf (b); askf (c); askf (d); { float complex t; CLR t = op; rec (); if (t != t) k++; } }
  X (z * y) X (z / y)
#undef X
  for (i = 0; i < 2 * N; i++) { double a = vd (i, i >= N), b = vd (i + 3, i >= N), c = vd (i + 5, 0), d = vd (i + 6, 0); double complex z = CMPLX (a, b), y = CMPLX (c, d); ask (a); ask (b); ask (c); ask (d); { double complex t; CLR t = cpow (z, y); rec (); if (t != t) k++; } }
  for (i = 0; i < 2 * N; i++) { float a = vf (i, i >= N), b = vf (i + 3, i >= N), c = vf (i + 5, 0), d = vf (i + 6, 0); float complex z = CMPLXF (a, b), y = CMPLXF (c, d); askf (a); askf (b); askf (c); askf (d); { float complex t; CLR t = cpowf (z, y); rec (); if (t != t) k++; } }
#define X(fn) for (i = 0; i < 2 * N; i++) { double a = vd (i, i >= N), b = vd (i + 3, i >= N); double complex z = CMPLX (a, b); ask (a); ask (b); { double t; CLR t = fn (z); rec (); if (t != t) k++; } } \
  for (i = 0; i < 2 * N; i++) { float a = vf (i, i >= N), b = vf (i + 3, i >= N); float complex z = CMPLXF (a, b); askf (a); askf (b); { float t; CLR t = fn##f (z); rec (); if (t != t) k++; } }
  X (cabs) X (carg)
#undef X
  fclose (out);
  for (i = 1; i < 6; i++) for (w = 0; w < 2; w++)
    {
      float x, y; double d; F a; a.w = i * 0x12345; x = a.f; a.w = w ? 0x3F800000 : i * 0x23456 + 0x7; y = a.f;
      r = remainderf (x, y); u.f = r; printf ("%08X %08X stored %08X", i * 0x12345, a.w, u.w);
      d = remainderf (x, y); { D q; q.d = d; printf ("  double %08X%08X", q.w[HI], q.w[!HI]); } u.f = (float) d; printf (" then float %08X", u.w);
      u.f = remainderf (x, y) + 0.0f; printf ("  +0 %08X", u.w); u.f = fmodf (x, y); printf ("  fmodf %08X\n", u.w);
    }
  printf ("%d\n", k); return 0;
}

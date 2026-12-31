/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* Every maths function's answers, for accuracy.py to check: acc FILE
   Built three ways on RISC OS (Build), and with GCC on Linux, where it writes what it was asked as well. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fenv.h>
#include <time.h>
#define N 3000					/* questions for each function, ordinary ones, then as many over its whole range */
typedef unsigned int word;
#ifdef __riscos
#define HI 0					/* a double's high word comes first */
#else
#define HI 1
#endif
typedef union { word w[2]; double d; } D;
typedef union { word w; float f; } F;

/* e: powers of two, ordinary from a to b, whole range from c to d; neg: may be negative */
#define ONE(X) \
  X(exp, -6,6,-1074,9,1) X(exp2, -6,6,-1074,9,1) X(expm1, -6,4,-1074,9,1) \
  X(log, -6,9,-1074,1023,0) X(log2, -6,9,-1074,1023,0) X(log10, -6,9,-1074,1023,0) X(log1p, -6,9,-1074,1023,0) \
  X(sin, -6,6,-1074,1023,1) X(cos, -6,6,-1074,1023,1) X(tan, -6,6,-1074,1023,1) \
  X(asin, -6,-1,-1074,-1,1) X(acos, -6,-1,-1074,-1,1) X(atan, -6,6,-1074,1023,1) \
  X(sinh, -6,6,-1074,9,1) X(cosh, -6,6,-1074,9,1) X(tanh, -6,4,-1074,9,1) \
  X(asinh, -6,9,-1074,1023,1) X(acosh, 0,9,0,1023,0) X(atanh, -6,-1,-1074,-1,1) \
  X(sqrt, -6,9,-1074,1023,0) X(cbrt, -6,9,-1074,1023,1) \
  X(erf, -6,2,-1074,9,1) X(erfc, -6,3,-1074,9,1) X(tgamma, -3,6,-1074,7,1) X(lgamma, -3,9,-1074,1000,1) \
  X(ceil, -6,20,-1074,1023,1) X(floor, -6,20,-1074,1023,1) X(trunc, -6,20,-1074,1023,1) X(round, -6,20,-1074,1023,1) X(rint, -6,20,-1074,1023,1)
#define TWO(X) \
  X(pow, -3,4,-1074,1023,0, -4,4,-60,60,1) X(atan2, -6,9,-1074,1023,1, -6,9,-1074,1023,1) X(hypot, -6,9,-1074,1023,1, -6,9,-1074,1023,1) \
  X(fmod, -6,9,-1074,1023,1, -6,9,-1074,1023,1) X(remainder, -6,9,-1074,1023,1, -6,9,-1074,1023,1) X(fdim, -6,9,-1074,1023,1, -6,9,-1074,1023,1)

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

int main (int argc, char **argv)
{
  int i, j; clock_t t = clock (); fenv_t env;
  if (argc < 2 || (out = fopen (argv[1], "wb")) == NULL) return 1;
  feholdexcept (&env);				/* errors don't stop it */
  seed = 2463534242u;
#define X(fn,a,b,c,d,n) \
  for (i = 0; i < 2 * N; i++) { double x = i < N ? pick (a, b, n) : pick (c, d, n); ask (x); put (fn (x)); } \
  for (i = 0; i < EDGES; i++) { double x = edged (i); ask (x); put (fn (x)); } \
  for (i = 0; i < 2 * N; i++) { float x = i < N ? pickf (a, b, n) : pickf (c, d, n); askf (x); putf (fn##f (x)); } \
  for (i = 0; i < EDGES; i++) { float x = edged_f (i); askf (x); putf (fn##f (x)); }
  ONE (X)
#undef X
#define X(fn,a,b,c,d,n,g,h,k,l,m) \
  for (i = 0; i < 2 * N; i++) { double x = i < N ? pick (a, b, n) : pick (c, d, n), y = i < N ? pick (g, h, m) : pick (k, l, m); ask (x); ask (y); put (fn (x, y)); } \
  for (i = 0; i < EDGES; i++) for (j = 0; j < EDGES; j++) { double x = edged (i), y = edged (j); ask (x); ask (y); put (fn (x, y)); } \
  for (i = 0; i < 2 * N; i++) { float x = i < N ? pickf (a, b, n) : pickf (c, d, n), y = i < N ? pickf (g, h, m) : pickf (k, l, m); askf (x); askf (y); putf (fn##f (x, y)); } \
  for (i = 0; i < EDGES; i++) for (j = 0; j < EDGES; j++) { float x = edged_f (i), y = edged_f (j); askf (x); askf (y); putf (fn##f (x, y)); }
  TWO (X)
#undef X
  /* + - * / and the 64-bit conversions, to be exactly right */
#define X(op) for (i = 0; i < 2 * N; i++) { double x = i < N ? pick (-6, 9, 1) : pick (-1074, 1023, 1), y = i < N ? pick (-6, 9, 1) : pick (-1074, 1023, 1); ask (x); ask (y); put (x op y); } \
  for (i = 0; i < EDGES; i++) for (j = 0; j < EDGES; j++) { double x = edged (i), y = edged (j); ask (x); ask (y); put (x op y); } \
  for (i = 0; i < 2 * N; i++) { float x = i < N ? pickf (-6, 9, 1) : pickf (-149, 127, 1), y = i < N ? pickf (-6, 9, 1) : pickf (-149, 127, 1); askf (x); askf (y); putf ((float) (x op y)); } \
  for (i = 0; i < EDGES; i++) for (j = 0; j < EDGES; j++) { float x = edged_f (i), y = edged_f (j); askf (x); askf (y); putf ((float) (x op y)); }
  X (+) X (-) X (*) X (/)
  i = ftell (out) > 0 && !ferror (out); fclose (out);
  fesetenv (&env);
  printf ("%s: %d s\n", i ? "written" : "couldn't write it", (int) ((clock () - t) / CLOCKS_PER_SEC));
  return !i;
}

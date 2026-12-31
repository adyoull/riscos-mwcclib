/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* The bits of the NaNs that each function and sum gives: nan FILE. (It prints them.) */
#include <stdio.h>
#include <math.h>
#include <complex.h>
#include <fenv.h>
#include <stdlib.h>
typedef union { unsigned w[2]; double d; } D;
typedef union { unsigned w; float f; } F;
static D v[] = {{{0,0}},{{0x80000000,0}},{{0x3FF00000,0}},{{0xBFF00000,0}},{{0x7FF00000,0}},{{0xFFF00000,0}},{{0x7FF80000,0}},{{0xFFF80000,0}},{{0x7FF80000,5}},{{0xFFFC1234,0x56789ABC}},{{0x7FF00000,1}},{{0xFFF12345,0x6789ABCD}}};
#define N 12
static void o (const char *n, int i, int j, double r) { D x; x.d = r; if (r != r) printf ("%s %d %d %08X %08X\n", n, i, j, x.w[0], x.w[1]); }
static void of (const char *n, int i, int j, float r) { F x; x.f = r; if (r != r) printf ("%s %d %d %08X\n", n, i, j, x.w); }
static float fl (int i) { F x; unsigned h = v[i].w[0]; x.w = (h & 0x80000000) | (((h >> 20 & 0x7FF) == 0x7FF) ? 0x7F800000 : (h & 0x7FFFFFFF) ? 0x3F800000 : 0) | (h & 0xFFFFF) << 3 | (((h >> 20 & 0x7FF) == 0x7FF) ? v[i].w[1] >> 29 | (v[i].w[1] == 1) : 0); return x.f; }
#define A(fn) for (i = 0; i < N; i++) o (#fn, i, 0, fn (v[i].d)); for (i = 0; i < N; i++) of (#fn "f", i, 0, fn##f (fl (i)));
#define B(fn) for (i = 0; i < N; i++) for (j = 0; j < N; j++) o (#fn, i, j, fn (v[i].d, v[j].d)); for (i = 0; i < N; i++) for (j = 0; j < N; j++) of (#fn "f", i, j, fn##f (fl (i), fl (j)));
int main (void)
{
  int i, j; fenv_t e; feholdexcept (&e);
#define X(p) for (i = 0; i < N; i++) for (j = 0; j < N; j++) { o (#p, i, j, v[i].d p v[j].d); } for (i = 0; i < N; i++) for (j = 0; j < N; j++) { float a = fl (i), b = fl (j); of ("f" #p, i, j, a p b); }
  X (+) X (-) X (*) X (/)
  for (i = 0; i < N; i++) { of ("narrow", i, 0, (float) v[i].d); o ("widen", i, 0, (double) fl (i)); o ("neg", i, 0, -v[i].d); }
  A (sqrt) A (sin) A (cos) A (tan) A (exp) A (log) A (log10) A (asin) A (acos) A (atan) A (sinh) A (cosh) A (tanh) A (log2) A (log1p) A (expm1) A (exp2) A (asinh) A (acosh) A (atanh)
  A (cbrt) A (erf) A (erfc) A (tgamma) A (lgamma) A (floor) A (ceil) A (trunc) A (round) A (rint) A (fabs) A (logb)
  B (pow) B (atan2) B (hypot) B (fmod) B (remainder) B (fmax) B (fmin) B (fdim) B (copysign) B (nextafter)
  for (i = 0; i < N; i++) for (j = 0; j < N; j++) { double complex z = csqrt (CMPLX (v[i].d, v[j].d)); o ("csqrtr", i, j, creal (z)); o ("csqrti", i, j, cimag (z));
    z = clog (CMPLX (v[i].d, v[j].d)); o ("clogr", i, j, creal (z)); o ("clogi", i, j, cimag (z)); z = CMPLX (v[i].d, v[j].d) * CMPLX (v[j].d, 1.0); o ("mulr", i, j, creal (z)); o ("muli", i, j, cimag (z));
    z = CMPLX (v[i].d, v[j].d) / CMPLX (v[j].d, 1.0); o ("divr", i, j, creal (z)); o ("divi", i, j, cimag (z)); z = cexp (CMPLX (v[i].d, v[j].d)); o ("cexpr", i, j, creal (z)); o ("cexpi", i, j, cimag (z)); }
  { char b[40]; o ("strtod", 0, 0, strtod ("nan", 0)); o ("nan", 0, 0, nan ("")); }
#ifndef MWC_FPA
#ifndef FASTB
  { static double t[] = {1e300, -1e300}; o ("dcos", 4, 0, __d_cos (v[4].d)); o ("dcos", 5, 0, __d_cos (v[5].d)); o ("dsin", 4, 0, __d_sin (v[4].d)); o ("dcos", 2, 0, __d_cos (t[0])); o ("dsin", 2, 0, __d_sin (t[0])); o ("dtan", 2, 0, __d_tan (t[0])); o ("dtan", 4, 0, __d_tan (v[4].d)); }
#endif
#endif
  fesetenv (&e); return 0;
}

/* Copyright (c) 2026 Andrew Youll. MIT licence. The functions round musl's: signs, rounding, parts. */
#include "shim.h"
#define fpc(x) ((x) != (x) ? 4 : (x) == 0 ? 0 : __builtin_isinf (x) ? 3 : __builtin_isnormal (x) ? 2 : 1)
int X(__fpclassifyd) (D a) { double d = in (a); return fpc (d); }
int X(__fpclassifyf) (D a) { float d = nin (a); return fpc (d); }
int X(__signbitd) (D a) { return (uint32_t) a >> 31; }
int X(isless) (D a, D b) { return in (a) < in (b); }
int X(islessequal) (D a, D b) { return in (a) <= in (b); }
int X(isgreater) (D a, D b) { return in (a) > in (b); }
int X(isgreaterequal) (D a, D b) { return in (a) >= in (b); }
int X(islessgreater) (D a, D b) { return in (a) < in (b) || in (a) > in (b); }
int X(isunordered) (D a, D b) { return in (a) != in (a) || in (b) != in (b); }
D X(fabs) (D a) { return a & ~0x80000000ull; }
F X(fabsf) (D a) { return fout (nin (a)) & 0x7FFFFFFF; }
D X(copysign) (D a, D b) { return (a & ~0x80000000ull) | (b & 0x80000000u); }
F X(copysignf) (D a, D b) { return (fout (nin (a)) & 0x7FFFFFFF) | ((uint32_t) b & 0x80000000u); }
E1 (sqrt) F1 (sqrtf)
D1 (floor) F1 (floorf) D1 (ceil) F1 (ceilf) D1 (trunc) F1 (truncf) D1 (rint) F1 (rintf) D1 (round) F1 (roundf)
D X(nearbyint) (D a) { return out (rint (in (a))); }
F X(nearbyintf) (D a) { return fout (rintf (nin (a))); }
int X(lrint) (D a) { return (int) rint (in (a)); }
int X(lrintf) (D a) { return (int) rintf (nin (a)); }
int X(lround) (D a) { return (int) round (in (a)); }
int X(lroundf) (D a) { return (int) roundf (nin (a)); }
/* (all whole numbers from 2^53 up, so the pieces are exact) */
static int64_t ll (double d) { double h; uint32_t lo; if (d != d) return 0; if (d >= 9223372036854775808.0) return INT64_MAX; if (d <= -9223372036854775808.0) return INT64_MIN;
  h = floor (d / 4294967296.0); lo = (uint32_t) (d - h * 4294967296.0); return (int64_t) (int) h << 32 | lo; }
int64_t X(llrint) (D a) { return ll (rint (in (a))); }
int64_t X(llrintf) (D a) { return ll (rintf (nin (a))); }
int64_t X(llround) (D a) { return ll (round (in (a))); }
int64_t X(llroundf) (D a) { return ll (roundf (nin (a))); }
D X(frexp) (D a, int *e) { double r; *e = 0; r = frexp (in (a), e); if (r != r || __builtin_isinf (r)) *e = 0; return out (r); }
F X(frexpf) (D a, int *e) { float r; *e = 0; r = frexpf (nin (a), e); if (r != r || __builtin_isinf (r)) *e = 0; return fout (r); }
D X(modf) (D a, uint32_t *p) { double w, r = modf (in (a), &w); put (p, w); return out (r); }
F X(modff) (D a, float *p) { return fout (modff (nin (a), p)); }
D X(ldexp) (D a, int n) { return chk (scalbn (in (a), n), &a, 1); }
F X(ldexpf) (D a, int n) { return fout (scalbnf (nin (a), n)); }
D X(scalbn) (D a, int n) { return out (scalbn (in (a), n)); }
F X(scalbnf) (D a, int n) { return fout (scalbnf (nin (a), n)); }
int X(ilogb) (D a) { return ilogb (in (a)) == FP_ILOGB0 && in (a) == 0 ? -0x7FFFFFFF : in (a) != in (a) ? (int) 0x80000000 : ilogb (in (a)); }
int X(ilogbf) (D a) { float f = nin (a); return f == 0 ? -0x7FFFFFFF : f != f ? (int) 0x80000000 : ilogbf (f); }
D1 (logb) F1 (logbf)
E2 (fmod) F2 (fmodf)
D X(remquo) (D a, D b, int *q) { return out (remquo (in (a), in (b), q)); }
F X(remquof) (D a, D b, int *q) { return fout (remquof (nin (a), nin (b), q)); }
D X(remainder) (D a, D b) { int q; return out (remquo (in (a), in (b), &q)); }
F X(remainderf) (D a, D b) { int q; return fout (remquof (nin (a), nin (b), &q)); }
D2 (fmax) F2 (fmaxf) D2 (fmin) F2 (fminf) D2 (fdim) F2 (fdimf) D2 (hypot) F2 (hypotf) D2 (nextafter) F2 (nextafterf)
F X(nexttowardf) (D a, D b)
{
  float x = nin (a); double y = in (b);
  if (x != x || y != y) return fout ((float) (x + y));
  if ((double) x == y) return fout ((float) y);
  return fout (nextafterf (x, (double) x < y ? __builtin_inff () : -__builtin_inff ()));
}
D X(fma) (D a, D b, D c) { return out (fma (in (a), in (b), in (c))); }
F X(fmaf) (D a, D b, D c) { return fout ((float) fmaf (nin (a), nin (b), nin (c))); }
D1 (cbrt) F1 (cbrtf)
/* <fenv.h>: VFP's flags are in the same places as FPA's. Nothing traps. */
static inline uint32_t rd (void) { uint32_t r; __asm__ volatile ("vmrs %0, fpscr" : "=r" (r)); return r; }
static inline void wr (uint32_t r) { __asm__ volatile ("vmsr fpscr, %0" : : "r" (r)); }
int X(feclearexcept) (int e) { wr (rd () & ~(e & 31)); return e & ~31; }
int X(fegetexceptflag) (uint32_t *p, int e) { *p = rd () & e & 31; return e & ~31; }
int X(fesetexceptflag) (const uint32_t *p, int e) { wr ((rd () & ~(e & 31)) | (*p & e & 31)); return e & ~31; }
int X(feraiseexcept) (int e) { wr (rd () | (e & 31)); return e & ~31; }
int X(fetestexcept) (int e) { return rd () & e & 31; }
int X(fegetround) (void) { return 0; }
int X(fesetround) (int r) { return r; }
int X(fegetenv) (uint32_t *p) { *p = rd (); return 0; }
int X(feholdexcept) (uint32_t *p) { uint32_t r = rd (); *p = r; wr (r & ~31); return 0; }
int X(fesetenv) (const uint32_t *p) { wr (p ? *p : 0); return 0; }
int X(feupdateenv) (const uint32_t *p) { uint32_t r = rd (); wr ((p ? *p : 0) | (r & 31)); return 0; }

/* Copyright (c) 2026 Andrew Youll. MIT licence. The functions round musl's, for MWC_FPA: signs, rounding, parts. */
#include "shim.h"
extern void imp___mwc_fpraise (int f) __attribute__ ((visibility ("hidden")));
extern D imp___mwc_slowd (D r, D a, D b, int op) __attribute__ ((visibility ("hidden")));
static inline uint32_t rd0 (void) { uint32_t r; __asm__ volatile ("vmrs %0, fpscr" : "=r" (r)); return r; }
static inline void wr0 (uint32_t r) { __asm__ volatile ("vmsr fpscr, %0" : : "r" (r)); }
static inline void ix (void) { uint32_t r = rd0 (); if (!(r & 16)) wr0 (r | 16); }
#define HUSH(e) { uint32_t s_ = rd0 (); __asm__ volatile ("" : : : "memory"); e; __asm__ volatile ("" : : : "memory"); wr0 (s_); }	/* CLib does it with errors and flags off */
/* FPA's errors: a signalling NaN, a number that doesn't fit */
#define SN(a) (((uint32_t) (a) << 1) >= 0xFFE00000u && !((uint32_t) (a) & 0x80000) && ((uint32_t) (a) << 12 | (uint32_t) ((a) >> 32)))
#define CK(a) if (__builtin_expect (((uint32_t) (a) << 1) >= 0xFFE00000u, 0) && SN (a)) imp___mwc_fpraise (1)
#define ISN(a) (((uint32_t) (a) << 1) > 0xFFE00000u || (((uint32_t) (a) << 1) == 0xFFE00000u && (uint32_t) ((a) >> 32)))
#define IS(a) (((uint32_t) (a) << 1) >= 0xFFE00000u)
#define NN(a, b) (!ISN (a) && !ISN (b))
#define QS { CK (a); CK (b); }
/* the NaN that FPEmulator gives: the first that was one, or its own, with a number for the reason */
static inline D nn (D a, D b) { return (ISN (a) ? a : b) | 0x80000; }
#define WHY(n) ((D) (uint32_t) ((n) << 29) << 32 | 0x7FF80000u | (n) >> 3)
static inline D remn (D a, D b) { return ISN (a) || ISN (b) ? nn (a, b) : IS (a) ? WHY (9) : WHY (10); }
static inline int64_t bits (D a) { int64_t v = (int64_t) (((D) (uint32_t) a & 0x7FFFFFFF) << 32 | (uint32_t) (a >> 32)); return (uint32_t) a >> 31 ? -v : v; }
/* a float argument comes as a double: the caller's narrowing would overflow, or be small */
#define NF(a) { uint32_t e_ = (uint32_t) (a) << 1 >> 21; if (__builtin_expect (e_ - 897 >= 1023 + 127 - 897, 0) && e_ < 2047 && (e_ || (a) & ~0x80000000ull)) imp___mwc_slowd (0, a, 0, 4); }
#undef D1
#undef F1
#undef D2
#undef F2
#define D1(n) D X(n) (D a) { CK (a); if (ISN (a)) return a | 0x80000; return out (n (in (a))); }
#define F1(n) F X(n) (D a) { CK (a); NF (a); return fout (n (nin (a))); }
#define D2(n) D X(n) (D a, D b) { CK (a); CK (b); return out (n (in (a), in (b))); }
#define F2(n) F X(n) (D a, D b) { CK (a); NF (a); CK (b); NF (b); return fout (n (nin (a), nin (b))); }
static int whole (double d, double was) { if (d != d || !(d > -2147483649.0 && d < 2147483648.0)) imp___mwc_fpraise (1); else if (d != was) ix (); return (int) d; }
static int fpc (D a) { uint32_t h = (uint32_t) a << 1, l = (uint32_t) (a >> 32); return h > 0xFFE00000u || (h == 0xFFE00000u && l) ? 4 : h == 0xFFE00000u ? 3 : h >> 21 ? 2 : h || l ? 1 : 0; }
static int fpcf (F a) { a <<= 1; return a > 0xFF000000u ? 4 : a == 0xFF000000u ? 3 : a >> 24 ? 2 : a ? 1 : 0; }
int X(__fpclassifyd) (D a) { return fpc (a); }
int X(__fpclassifyf) (D a) { return ISN (a) ? 4 : fpcf (fout (nin (a))); }
int X(__signbitd) (D a) { return (uint32_t) a & 0x80000000; }	/* (CLib's isn't 1) */
int X(isless) (D a, D b) { QS; return NN (a, b) && bits (a) < bits (b); }
int X(islessequal) (D a, D b) { QS; return NN (a, b) && bits (a) <= bits (b); }
int X(isgreater) (D a, D b) { QS; return NN (a, b) && bits (a) > bits (b); }
int X(isgreaterequal) (D a, D b) { QS; return NN (a, b) && bits (a) >= bits (b); }
int X(islessgreater) (D a, D b) { QS; return NN (a, b) && bits (a) != bits (b); }
int X(isunordered) (D a, D b) { QS; return !NN (a, b); }
D X(fabs) (D a) { return a & ~0x80000000ull; }
F X(fabsf) (D a) { NF (a); return fout (nin (a)) & 0x7FFFFFFF; }
D X(copysign) (D a, D b) { return (a & ~0x80000000ull) | (b & 0x80000000u); }
F X(copysignf) (D a, D b) { NF (a); return (fout (nin (a)) & 0x7FFFFFFF) | ((uint32_t) b & 0x80000000u); }

D1 (floor) F1 (floorf) D1 (ceil) F1 (ceilf) D1 (trunc) F1 (truncf) D1 (rint) F1 (rintf)
/* as CLib does it, wrong for odd numbers from 2^52 (2^23) to twice that */
static double rnd5 (double x) { double y; if (x != x || x == 0) return x; y = trunc (fabs (x) + 0.5); return __builtin_signbit (x) ? -y : y; }
static float rnd5f (float x) { float y; if (x != x || x == 0) return x; y = truncf (fabsf (x) + 0.5f); return __builtin_signbit (x) ? -y : y; }
D X(round) (D a) { volatile double r; CK (a); if (ISN (a)) return a | 0x80000; HUSH (r = rnd5 (in (a))) return out (r); }
F X(roundf) (D a) { volatile float r; CK (a); NF (a); { volatile float x = nin (a); HUSH (r = rnd5f (x)) } return fout (r); }
D X(nearbyint) (D a) { volatile double r; if (ISN (a)) return a | 0x80000; HUSH (r = rint (in (a))) return out (r); }
F X(nearbyintf) (D a) { volatile float r; CK (a); NF (a); { volatile float x = nin (a); HUSH (r = rintf (x)) } return fout (r); }
int X(lrint) (D a) { volatile double r; HUSH (r = rint (in (a))) return whole (r, in (a)); }
int X(lrintf) (D a) { volatile float r, x; NF (a); x = nin (a); HUSH (r = rintf (x)) return whole (r, x); }
int X(lround) (D a) { double d = in (a); volatile double r; HUSH (r = trunc (d) == d ? d : rnd5 (d)) return whole (r, d); }
int X(lroundf) (D a) { volatile float d; volatile double r; NF (a); d = nin (a); HUSH (r = truncf (d) == d ? d : rnd5 (d)) return whole (r, d); }	/* (its sum isn't rounded to float) */
/* (all whole numbers from 2^53 up, so the pieces are exact) */
static int64_t ll (double d) { volatile double h; uint32_t lo; if (d != d || !(d >= -9223372036854775808.0 && d < 9223372036854775808.0)) imp___mwc_fpraise (1 | 128); if (d != d) return 0; if (d >= 9223372036854775808.0) return INT64_MAX; if (d <= -9223372036854775808.0) return INT64_MIN;
  HUSH (h = floor (d / 4294967296.0)) lo = (uint32_t) (d - h * 4294967296.0); return (int64_t) (int) h << 32 | lo; }
static int64_t llneg (float x, int away)
{
  volatile float t, f; uint64_t m;
  HUSH (t = truncf (x))
  if ((fout (x) << 1) >= 0xFF000000u || t == x) return ll (x);
  ix (); f = fabsf (x - t); m = (uint64_t) ll (t);
  if (away ? f >= 0.5f : f > 0.5f || (f == 0.5f && ((uint32_t) m & 1))) m = (m & 0xFFFFFFFF00000000ull) | (uint32_t) ((uint32_t) m + (__builtin_signbit (x) ? -1 : 1));
  return (int64_t) m;
}
static int64_t llx (double r, double was) { int64_t v = ll (r); if (r != was && r == r) ix (); return v; }
int64_t X(llrint) (D a) { volatile double r; HUSH (r = rint (in (a))) return llx (r, in (a)); }
int64_t X(llrintf) (D a) { NF (a); return llneg (nin (a), 0); }
int64_t X(llround) (D a) { volatile double r; HUSH (r = round (in (a))) return llx (r, in (a)); }
int64_t X(llroundf) (D a) { NF (a); return llneg (nin (a), 1); }


/* FPEmulator's RMF gives back a small first operand as it has it inside, if that's a subnormal */
#define HE(d) ((uint32_t) (d) << 1 >> 21)
D X(remainder) (D a, D b) { int q; if (!HE (a) && (a & ~0x80000000ull) && HE (b) >= 3 && HE (b) < 2047) return (D) (((uint32_t) a << 11 | (uint32_t) (a >> 32) >> 21) & 0x7FFFFFFF) << 32 | (((uint32_t) a & 0x80000000u) | 0x3C01); volatile double r; HUSH (r = remquo (in (a), in (b), &q)) if (r != r && (SN (a) || SN (b) || (in (a) == in (a) && in (b) == in (b)))) imp___mwc_fpraise (1); return r != r ? remn (a, b) : out (r); }
F X(remainderf) (D a, D b) { int q; CK (a); NF (a); CK (b); NF (b); { F p = fout (nin (a)), s = fout (nin (b)); if (!(p << 1 >> 24) && (p << 1) && (s << 1 >> 24) >= 3 && (s << 1 >> 24) < 255) return (p & 0x80000000u) | 0x3F81; } volatile float x = nin (a), y = nin (b), r; HUSH (r = remquof (x, y, &q)) if (r != r && (SN (a) || SN (b) || (in (a) == in (a) && in (b) == in (b)))) imp___mwc_fpraise (1); return r != r ? fout ((float) in (ISN (a) || ISN (b) ? nn (a, b) : x - x != 0 ? WHY (9) : WHY (10))) : fout (r); }
/* That answer is right once it's stored, but FPEmulator still has it as it was. So making it the other size, which is a store too,
   gives something else. cc has a call to _f2d or _d2f straight after ours for that. If what comes after shows that the answer's
   stored or given to a function, this does it, and goes back past it. The same for floor and so on, which leave it as it is. In
   a sum, FPA's answer depends on the other number too: that's left alone, and isn't always as FPA's.
   From s.mwxodd, which has ops and the frame, w: a, b, r4, where to go back to, -, and 0 for the float ones, 1 for the double ones. r0 and r1: the answer.
   No VFP here, and nothing after ARMv4, as there may be none. */
static __attribute__ ((target ("arch=armv4"), always_inline)) inline int next (const uint32_t *p, const uint32_t *ops)	/* which of ops a BL is to; -1: none */
{
  uint32_t to; int i;
  if (*p >> 24 != 0xEB) return -1;
  to = (uint32_t) (p + 2) + ((int32_t) (*p << 8) >> 6);
  for (i = 0; ops[i] != 1; i++) if (ops[i] == to) return i;
  return -1;
}
/* What happens to the answer (in r0, and r1 if it's a double) from p on? 1: it's stored; 2: it's given to a function, or handed
   back to who called this one; 0: something else, or a sum or one of <math.h>'s that FPA has an instruction for */
static __attribute__ ((target ("arch=armv4"), noinline)) int use (const uint32_t *p, const uint32_t *ops, int d)
{
  int n;
  for (n = 0; n < 10; n++, p++)
  {
    uint32_t q = *p, rd = q >> 12 & 15, rm = q & 15;
    if (q >> 28 != 14) return 0;
    if (q >> 24 == 0xEB) return next (p, ops) >= 0 ? 0 : 2;
    if (q >> 24 == 0xEA || (q & 0x0E108000) == 0x08108000 || (q & 0x0FFFFFFF) == 0x01A0F00E) return 2;	/* B; LDM with pc; MOV pc, lr */
    if ((q & 0x0C500000) == 0x04000000) { if (rd == 0) return 1; }		/* STR rd */
    else if ((q & 0x0E100000) == 0x08000000) { if (q & 1) return 1; }		/* STM */
    else if ((q & 0x0FFF0FF0) == 0x01A00000) { if (rd == 15 || rd < 2 || (rm <= d && rd > 3)) return 0; }	/* MOV rd, rm: kept for later? */
    else if ((q & 0x0C500000) == 0x04100000 || (q & 0x0E000000) == 0x02000000) { if (rd == 15 || rd <= (uint32_t) d) return 0; }	/* LDR rd; rd = rn op #n */
    else return 0;
  }
  return 0;
}
__attribute__ ((target ("arch=armv4"))) void X(odd) (uint32_t *w, uint32_t r0, uint32_t r1, const uint32_t *ops)
{
  D a = (D) w[1] << 32 | w[0], b = (D) w[3] << 32 | w[2]; int d = w[7], i, t; uint32_t x, s = (uint32_t) a & 0x80000000u; const uint32_t *p = (const uint32_t *) (w[5] & ~3u);
  w[0] = r0; w[1] = r1; i = next (p, ops);
  if (d)
  {
    if (HE (a) || !(a & ~0x80000000ull) || HE (b) < 3 || HE (b) >= 2047) return;
    if (i == 1) { if (use (p + 1, ops, 0) == 1) { w[0] = s | 0x3C01; w[5] += 4; } }		/* _d2f */
    else if (i >= 2 && i <= 5) { if (use (p + 1, ops, 1)) w[5] += 4; }		/* floor, ceil, trunc, rint */
    return;
  }
  if (i || HE (b) < 0x383 || HE (b) >= 2047) return;
  t = 926 - HE (a); if (t < 30 || t > 52) return;		/* x: a as a float */
  x = ((uint32_t) a & 0xFFFFF) | 0x100000; x = t >= 32 ? x >> (t - 32) : x << (32 - t) | (uint32_t) (a >> 32) >> t;
  i = next (p + 1, ops);
  if (i == 11 || i == 12) { w[0] = s | x; return; }		/* sinf and atanf see the number itself */
  if (i >= 6 && i <= 10) { if (use (p + 2, ops, 0) == 1) { if (i == 10) w[0] = r0 & 0x7FFFFFFF; w[5] += 8; } return; }		/* floorf, ceilf, truncf, rintf, fabsf */
  if (i >= 2 && i <= 5) { if (use (p + 2, ops, 1)) { w[0] = s | 0x3F81; w[1] = x << 8; w[5] += 8; } return; }
  if (use (p + 1, ops, 1)) { w[0] = s | 0x3F81; w[1] = x << 8; w[5] += 4; }
}
D2 (fmax) F2 (fmaxf) D2 (fmin) F2 (fminf)
/* past the biggest number is an overflow */
D X(nextafter) (D a, D b) { D r; CK (a); CK (b); if (!NN (a, b)) return nn (a, b); r = out (nextafter (in (a), in (b))); if (__builtin_expect (IS (r), 0) && !IS (a) && !ISN (r)) imp___mwc_fpraise (4 | 32); if (!((uint32_t) r << 1 >> 21) && in (a) != in (b)) imp___mwc_fpraise (24); return r; }
F X(nextafterf) (D a, D b) { F r; CK (a); NF (a); CK (b); NF (b); r = fout (nextafterf (nin (a), nin (b))); if (__builtin_expect ((r << 1) == 0xFF000000u, 0) && !IS (a)) imp___mwc_fpraise (4 | 32); if (!(r << 1 >> 24) && nin (a) != nin (b)) imp___mwc_fpraise (24); return r; }
F X(nexttowardf) (D a, D b)
{
  float x; double y; CK (b); NF (a); x = nin (a); y = in (b);
  if (x != x || y != y) return fout ((float) (x + y));
  if ((double) x == y) return fout ((float) y);
  F r = fout (nextafterf (x, (double) x < y ? __builtin_inff () : -__builtin_inff ()));
  if ((r << 1) == 0xFF000000u && (fout (x) << 1) != 0xFF000000u) imp___mwc_fpraise (4 | 32);
  if (!(r << 1 >> 24)) imp___mwc_fpraise (24);
  return r;
}
/* <fenv.h>: VFP's flags are in the same places as FPA's, but for underflow, which is in bit 7 (see core_x.s). Whether errors stop the program is one
   bit, QC in the FPSCR (1: they don't), so that it's each thread's own; in a saved environment
   it's bits 16 to 18, as in the FPSR. (Nothing else uses QC but NEON's saturating sums.) */
#define QC (1u << 27)
static inline uint32_t rd (void) { uint32_t r = rd0 (); return (r & ~8u) | (r >> 4 & 8); }
static inline void wr (uint32_t r) { wr0 ((r & ~0x88u) | (r & 8) << 4); }
static inline uint32_t env (uint32_t r) { return (r & 31) | (r & QC ? 0 : 7u << 16); }
static inline uint32_t unenv (uint32_t v) { return (v & 31) | (v >> 16 & 7 ? 0 : QC); }
int X(feclearexcept) (int e) { wr (rd () & ~(e & 31)); return e & ~31; }
int X(fegetexceptflag) (uint32_t *p, int e) { *p = rd () & e & 31; return e & ~31; }
int X(fesetexceptflag) (const uint32_t *p, int e) { wr ((rd () & ~(e & 31)) | (*p & e & 31)); return e & ~31; }
int X(feraiseexcept) (int e) { if (e & 31) imp___mwc_fpraise ((e & 31) | 64); return e & ~31; }
int X(fetestexcept) (int e) { return rd () & e & 31; }
int X(fegetround) (void) { return 0; }
int X(fesetround) (int r) { return r; }
int X(fegetenv) (uint32_t *p) { *p = env (rd ()); return 0; }
int X(feholdexcept) (uint32_t *p) { *p = env (rd ()); wr (QC); return 0; }
int X(fesetenv) (const uint32_t *p) { wr (unenv (p ? *p : 7u << 16)); return 0; }
int X(feupdateenv) (const uint32_t *p) { uint32_t r = rd () & 31; wr (unenv (p ? *p : 7u << 16)); if (r) imp___mwc_fpraise (r | 64); return 0; }

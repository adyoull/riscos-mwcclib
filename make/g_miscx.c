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
/* What the program does next with that answer. It's right if it's stored, but FPEmulator still has it as it was, so a sum, or a
   store as the other size, sees something else. cc's code goes straight on to one of the routines in ops, or gets the other
   number ready first, and the address to go back to says where that code is. From s.mwxodd, which has ops and the frame, w: a, b, r4,
   where to go back to, -, and 0 for fmodf, 1 for fmod (and the remainders). r0 and r1: the answer. */
__attribute__ ((target ("arch=armv4"))) void X(odd) (uint32_t *w, uint32_t r0, uint32_t r1, const uint32_t *ops)
{
  D a = (D) w[1] << 32 | w[0], b = (D) w[3] << 32 | w[2]; int d = w[7], n, i, at[4], t, wide = 0; uint32_t x, x1 = 0, s, x2, *p = (uint32_t *) (w[5] & ~3u);
  w[0] = r0; w[1] = r1; s = (uint32_t) a & 0x80000000u;
  if (d) { if (HE (a) || !(a & ~0x80000000ull) || HE (b) < 3 || HE (b) >= 2047) return; x = (uint32_t) a; x1 = (uint32_t) (a >> 32); }
  else { if (HE (b) < 0x383 || HE (b) >= 2047) return; t = 926 - HE (a); if (t < 30 || t > 52) return; x = ((uint32_t) a & 0xFFFFF) | 0x100000;
    x = s | (t >= 32 ? x >> (t - 32) : x << (32 - t) | (uint32_t) (a >> 32) >> t); }	/* (as a float; no VFP here, as there may be none) */
  at[0] = 1; at[1] = d ? 2 : 0; at[2] = at[3] = 0;		/* where the answer is: 1, its first word; 2, its second */
  again:
  for (n = 0;; n++, p++)
  {
    uint32_t q = *p, rd = q >> 12 & 15, rn = q >> 16 & 15;
    if (q >> 24 == 0xEB) break;
    if (n == 8 || q >> 28 != 14) goto stop;
    if ((q & 0x0FF00FFF) == 0x02200102 && rd == rn && rd < 4) continue;		/* EOR rd, rd, #1 << 31: a minus sign, for later */
    if ((q & 0x0FFF0FF0) == 0x01A00000) { t = (q & 15) < 4 ? at[q & 15] : 0; if (rd < 4) at[rd] = t; else if (t || rd == 15) goto stop; }	/* MOV rd, rm */
    else if (((q & 0x0E100000) == 0x02000000 && (q >> 23 & 3) != 2) || (q & 0x0F700000) == 0x05100000 || (q & 0x0F700000) == 0x05000000)
    { if ((q & 0x0F100000) == 0x05000000) goto stop; if ((rn < 4 && at[rn]) || rd == 15) goto stop; if (rd < 4) at[rd] = 0; }		/* rd = rn op #n; LDR rd, [rn, #n] */
    else if ((q & 0x0FE00000) == 0x03A00000 || (q & 0x0FE00000) == 0x03E00000) { if (rd == 15) goto stop; if (rd < 4) at[rd] = 0; }	/* MOV or MVN rd, #n */
    else goto stop;
  }
  { uint32_t to = (uint32_t) (p + 2) + ((int32_t) (*p << 8) >> 6); for (i = 0; ops[i] != 1 && (ops[i] & ~1u) != to; i++); if (ops[i] == 1) goto stop; }
  t = d || wide ? at[0] == 1 && at[1] == 2 ? 1 : at[2] == 1 && at[3] == 2 ? 2 : 0 : at[0] == 1 ? 1 : at[1] == 1 ? 2 : 0;	/* its first number, or its second */
  if (!t) goto stop;
  if (i < 2)
  {
    if (n || i != d || wide) goto stop;
    if (d) { w[0] = s | 0x3C01; w[5] += 4; return; }		/* _d2f: done here, so go back past it */
    wide = 1; at[0] = 1; at[1] = 2; at[2] = at[3] = 0; p++; goto again;		/* _f2d: what's after that? */
  }
  if (i < 11)		/* floor and so on (the float ones have a double given to them): the same */
  { if (n || (i < 6 ? !d : !wide)) goto stop; if (i == 10 && s) { w[0] = x; return; } w[5] += d ? 4 : 8; return; }	/* (but a square root of a negative is an error) */
  i -= 11; if ((i & 1) != (d | wide)) goto stop;
  x2 = d ? 0xFFFFF : 0x7FFFFF;
  switch (i >> 1)
  {
    case 0: w[0] = s; w[1] = 0; return;		/* multiply */
    case 1: case 2: if (t == (i >> 1)) { imp___mwc_fpraise (2); w[0] = s | (d ? 0x7FF00000 : 0x7F800000); w[1] = 0; return; }	/* divide, and the other way round */
    case 3: case 4: case 5: w[0] = x; if (d) w[1] = x1; return;		/* add, subtract: the number itself */
    default: w[0] = s | (wide ? x : x2); if (d) w[1] = ~0u; return;		/* compare: bigger than the other subnormals */
  }
  stop:
  if (wide) { w[0] = s | 0x3F81; w[1] = x << 9 >> 1; w[5] += 4; }		/* _f2d: done here */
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

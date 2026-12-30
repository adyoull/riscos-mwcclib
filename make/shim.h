/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
   DDE C (/softfp) passes a double as two registers, high word first; VFP and GCC have
   the low word first. A float argument to an ordinary function arrives as a double. */
#include <stdint.h>
#include <math.h>
typedef uint64_t D; typedef uint32_t F;
static inline double in (D a) { union { uint32_t w[2]; double d; } u; u.w[0] = (uint32_t)(a >> 32); u.w[1] = (uint32_t)a; return u.d; }
static inline D out (double d) { union { uint32_t w[2]; double d; } u; u.d = d; return ((D)u.w[0] << 32) | u.w[1]; }
static inline float fin (F a) { union { uint32_t w; float f; } u; u.w = a; return u.f; }
static inline F fout (float f) { union { uint32_t w; float f; } u; u.f = f; return u.w; }
static inline float nin (D a) { return (float) in (a); }
static inline void put (uint32_t *p, double d) { D r = out (d); p[0] = (uint32_t) r; p[1] = (uint32_t)(r >> 32); }
#define X(n) __attribute__ ((used, noinline, visibility ("default"), section (".text.X_" #n))) X_##n
extern D imp___mwc_matherr (D r, const D *args, int n) __attribute__ ((visibility ("hidden")));
static inline D chk (double r, const D *a, int n)
{ D o = out (r); return __builtin_expect (((uint32_t) o << 1) >= 0xFFE00000u, 0) ? imp___mwc_matherr (o, a, n) : o; }
#define D1(n) D X(n) (D a) { return out (n (in (a))); }
#define F1(n) F X(n) (D a) { return fout (n (nin (a))); }
#define D2(n) D X(n) (D a, D b) { return out (n (in (a), in (b))); }
#define F2(n) F X(n) (D a, D b) { return fout (n (nin (a), nin (b))); }
/* the C90 ones set errno */
#define E1(n) D X(n) (D a) { return chk (n (in (a)), &a, 1); }
#define E2(n) D X(n) (D a, D b) { D v[2]; v[0] = a; v[1] = b; return chk (n (in (a), in (b)), v, 2); }

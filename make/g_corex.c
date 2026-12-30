/* Copyright (c) 2026 Andrew Youll. MIT licence. What the compiler calls for -apcs /softfp. */
#include "shim.h"
extern void imp___mwc_slowll (D a, int uns) __attribute__ ((visibility ("hidden")));
/* (the sums themselves are in core.s) */
/* 64-bit integers: low word first, in both */
static inline double u2d (uint64_t v) { return (double) (uint32_t) (v >> 32) * 4294967296.0 + (double) (uint32_t) v; }
static inline double s2d (int64_t v) { return (double) (int32_t) (v >> 32) * 4294967296.0 + (double) (uint32_t) v; }
D X(_ll_uto_d) (uint64_t v) { return out (u2d (v)); }
D X(_ll_sto_d) (int64_t v) { return out (s2d (v)); }
/* to float in one rounding: over 53 bits, keep the bits that fall off as one sticky bit */
static inline uint64_t stick (uint64_t v) { return v >> 53 ? (v & ~0x7FFull) | ((v & 0x7FF) != 0) << 11 : v; }
F X(_ll_uto_f) (uint64_t v) { return fout ((float) u2d (stick (v))); }
F X(_ll_sto_f) (int64_t v) { return fout (v < 0 ? -(float) u2d (stick (-(uint64_t) v)) : (float) u2d (stick (v))); }
static void ix (void) { uint32_t r; __asm__ volatile ("vmrs %0, fpscr" : "=r" (r)); if (!(r & 16)) __asm__ volatile ("vmsr fpscr, %0" : : "r" (r | 16)); }
static uint64_t mag (double d, int *e)	/* |d| cut to an integer; *e: 1 too big */
{
  union { double d; uint64_t u; } u; int x; uint64_t m; u.d = d; x = (int) (u.u >> 52 & 0x7FF) - 1075; *e = 0;
  if (x < -52) { if (d != 0) ix (); return 0; }
  m = (u.u & 0xFFFFFFFFFFFFFull) | 1ull << 52;
  if (x < 0) { if (m << (64 + x)) ix (); return m >> -x; }
  if (x > 11) { *e = 1; return 0; }
  return m << x;
}
static uint64_t d2u (double d) { int e; uint64_t m; if (d != d) return 0; m = mag (d, &e); if (e) return d < 0 ? 1ull << 63 : ~0ull; return d < 0 ? -m : m; }
static int64_t d2s (double d) { int e; uint64_t m; if (d != d) return 0; m = mag (d, &e); if (e || m >> 63) return d < 0 ? INT64_MIN : INT64_MAX; return d < 0 ? -m : m; }
#define HI(v, n) (((uint32_t) (v) << 1 >> 21) >= (n))	/* (D: the high word is the low half) */
static inline D hi (double d) { return out (d); }
uint64_t X(_ll_ufrom_d) (D a) { if ((int32_t) (uint32_t) a < 0 || HI (a, 1023 + 63)) imp___mwc_slowll (a, 1); if ((int32_t) (uint32_t) a < 0) { if (in (a) > -1 && in (a) != 0) ix (); return 0; } return d2u (in (a)); }
int64_t X(_ll_sfrom_d) (D a) { if (HI (a, 1023 + 63)) imp___mwc_slowll (a, 0); return d2s (in (a)); }
uint64_t X(_ll_ufrom_f) (F a) { D v = hi (fin (a)); if ((int32_t) (uint32_t) v < 0 || HI (v, 1023 + 63)) imp___mwc_slowll (v, 1); if ((int32_t) (uint32_t) v < 0) { if (fin (a) > -1 && fin (a) != 0) ix (); return 0; } return d2u (fin (a)); }
int64_t X(_ll_sfrom_f) (F a) { D v = hi (fin (a)); if (HI (v, 1023 + 63)) imp___mwc_slowll (v, 0); return d2s (fin (a)); }

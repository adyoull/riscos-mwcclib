/* Copyright (c) 2026 Andrew Youll. MIT licence. Sums in whole numbers, for machines without
   VFP: LLVM's routines (softfp), rounded exactly as VFP and FPA do, ARMv4 code. Each FPA
   instruction on its own costs a trap, and with /softfp they are all on their own. */
#include <stdint.h>
typedef uint64_t D; typedef uint32_t F;
#define X(n) __attribute__ ((used, noinline, visibility ("default"), section (".text.X___mwc_s" #n))) X___mwc_s##n
static inline double in (D a) { union { uint32_t w[2]; double d; } u; u.w[0] = (uint32_t)(a >> 32); u.w[1] = (uint32_t)a; return u.d; }
static inline D out (double d) { union { uint32_t w[2]; double d; } u; u.d = d; return ((D)u.w[0] << 32) | u.w[1]; }
static inline float fin (F a) { union { uint32_t w; float f; } u; u.w = a; return u.f; }
static inline F fout (float f) { union { uint32_t w; float f; } u; u.f = f; return u.w; }
D X(_dadd) (D a, D b) { return out (in (a) + in (b)); }
D X(_dsub) (D a, D b) { return out (in (a) - in (b)); }
D X(_drsb) (D a, D b) { return out (in (b) - in (a)); }
D X(_dmul) (D a, D b) { return out (in (a) * in (b)); }
D X(_ddiv) (D a, D b) { return out (in (a) / in (b)); }
D X(_drdiv) (D a, D b) { return out (in (b) / in (a)); }
F X(_fadd) (F a, F b) { return fout (fin (a) + fin (b)); }
F X(_fsub) (F a, F b) { return fout (fin (a) - fin (b)); }
F X(_frsb) (F a, F b) { return fout (fin (b) - fin (a)); }
F X(_fmul) (F a, F b) { return fout (fin (a) * fin (b)); }
F X(_fdiv) (F a, F b) { return fout (fin (a) / fin (b)); }
F X(_frdiv) (F a, F b) { return fout (fin (b) / fin (a)); }
D X(_dneg) (D a) { return a ^ 0x80000000u; }
F X(_fneg) (F a) { return a ^ 0x80000000u; }
/* compares: as whole numbers. bits () orders them, -0 with 0 */
#define NAND(h, l) (((h) << 1) > 0xFFE00000u || (((h) << 1) == 0xFFE00000u && (l)))
static inline int64_t bits (D a) { int64_t v = (int64_t) (((D) (uint32_t) a & 0x7FFFFFFF) << 32 | (uint32_t) (a >> 32)); return (uint32_t) a >> 31 ? -v : v; }
static inline int32_t fbits (F a) { int32_t v = (int32_t) (a & 0x7FFFFFFF); return a >> 31 ? -v : v; }
#define NN(a, b) (!NAND ((uint32_t) (a), (uint32_t) ((a) >> 32)) && !NAND ((uint32_t) (b), (uint32_t) ((b) >> 32)))
#define FNN(a, b) (((a) << 1) <= 0xFF000000u && ((b) << 1) <= 0xFF000000u)
#define C(n, op) int X(_d##n) (D a, D b) { return NN (a, b) && bits (a) op bits (b); } int X(_f##n) (F a, F b) { return FNN (a, b) && fbits (a) op fbits (b); }
C (eq, ==) C (gr, >) C (geq, >=) C (ls, <) C (leq, <=)
int X(_dneq) (D a, D b) { return !NN (a, b) || bits (a) != bits (b); }
int X(_fneq) (F a, F b) { return !FNN (a, b) || fbits (a) != fbits (b); }
int X(_islessgreater) (D a, D b) { return NN (a, b) && bits (a) != bits (b); }
int X(_isunordered) (D a, D b) { return !NN (a, b); }
D X(_dflt) (int a) { return out (a); }
D X(_dfltu) (unsigned a) { return out (a); }
F X(_fflt) (int a) { return fout (a); }
F X(_ffltu) (unsigned a) { return fout (a); }
int X(_dfix) (D a) { return !NN (a, a) ? 0 : (int) in (a); }
unsigned X(_dfixu) (D a) { return !NN (a, a) ? 0 : (uint32_t) a >> 31 ? (unsigned) (int) in (a) : (unsigned) in (a); }
int X(_ffix) (F a) { return !FNN (a, a) ? 0 : (int) fin (a); }
unsigned X(_ffixu) (F a) { return !FNN (a, a) ? 0 : a >> 31 ? (unsigned) (int) fin (a) : (unsigned) fin (a); }
F X(_d2f) (D a) { return fout ((float) in (a)); }
D X(_f2d) (F a) { return out (fin (a)); }
/* 64-bit whole numbers, as in g_core.c */
static inline double u2d (uint64_t v) { return (double) (uint32_t) (v >> 32) * 4294967296.0 + (double) (uint32_t) v; }
static inline uint64_t stick (uint64_t v) { return v >> 53 ? (v & ~0x7FFull) | (uint64_t) ((v & 0x7FF) != 0) << 11 : v; }
D X(_ll_uto_d) (uint64_t v) { return out (u2d (v)); }
D X(_ll_sto_d) (int64_t v) { return v < 0 ? out (u2d (-(uint64_t) v)) ^ 0x80000000u : out (u2d (v)); }
F X(_ll_uto_f) (uint64_t v) { return fout ((float) u2d (stick (v))); }
F X(_ll_sto_f) (int64_t v) { return v < 0 ? fout ((float) u2d (stick (-(uint64_t) v))) ^ 0x80000000u : fout ((float) u2d (stick (v))); }
static uint64_t mag (D a, int *e)	/* |a| cut to a whole number; *e: 1 too big */
{
  int x = (int) ((uint32_t) a >> 20 & 0x7FF) - 1075; uint64_t m = ((D) (uint32_t) a << 32 | (uint32_t) (a >> 32)); *e = 0;
  if (x < -52) return 0;
  m = (m & 0xFFFFFFFFFFFFFull) | 1ull << 52;
  if (x < 0) return m >> -x;
  if (x > 11) { *e = 1; return 0; }
  return m << x;
}
static int nan1 (D a) { return NAND ((uint32_t) a, (uint32_t) (a >> 32)); }
static uint64_t d2u (D a) { int e; uint64_t m; if (nan1 (a)) return 0; m = mag (a, &e); if (e) return (uint32_t) a >> 31 ? 1ull << 63 : ~0ull; return (uint32_t) a >> 31 ? -m : m; }
static int64_t d2s (D a) { int e; uint64_t m; if (nan1 (a)) return 0; m = mag (a, &e); if (e || m >> 63) return (uint32_t) a >> 31 ? INT64_MIN : INT64_MAX; return (uint32_t) a >> 31 ? -m : m; }
uint64_t X(_ll_ufrom_d) (D a) { return d2u (a); }
int64_t X(_ll_sfrom_d) (D a) { return d2s (a); }
uint64_t X(_ll_ufrom_f) (F a) { return d2u (out (fin (a))); }
int64_t X(_ll_sfrom_f) (F a) { return d2s (out (fin (a))); }
/* what GCC and LLVM call */
int __clzsi2 (uint32_t x) { int n = 0; if (!(x >> 16)) n = 16, x <<= 16; if (!(x >> 24)) n += 8, x <<= 8; if (!(x >> 28)) n += 4, x <<= 4; if (!(x >> 30)) n += 2, x <<= 2; return n + !(x >> 31); }

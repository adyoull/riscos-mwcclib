/* (MWC_FPA: with FPA's errors) */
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
/* the same with FPA's errors */
#define T(n) __attribute__ ((used, noinline, visibility ("default"), section (".text.X___mwc_t" #n))) X___mwc_t##n
#define S(n) X___mwc_s##n
#define V extern __attribute__ ((visibility ("hidden")))
V D imp___mwc_slowd (D, D, D, int); V F imp___mwc_slowf (F, F, F, int); V int imp___mwc_slowc (D, D, int, int); V int imp___mwc_slowcf (F, F, int, int); V int imp___mwc_slowi (D, int, int); V int imp___mwc_slowif (F, int, int); V void imp___mwc_slowll (D, int);
#define BIG(h) (((h) << 1) >= 0xFFE00000u)
#define FBIG(h) (((h) << 1) >= 0xFF000000u)
/* what's lost: noted once (the inexact flag stays until it's cleared), so mostly this costs one look */
V void imp___mwc_sfnote (int); V int imp___mwc_sfget (void);
#define IXS(lost) { if (!(imp___mwc_sfget () & 16) && (lost)) imp___mwc_sfnote (16); }
static uint64_t odd (uint64_t m) { if (!m) return 0; while (!(m & 0xFFFF)) m >>= 16; while (!(m & 15)) m >>= 4; while (!(m & 1)) m >>= 1; return m; }
static int wide (uint64_t m) { return m >> 32 ? 64 - __clzsi2 ((uint32_t) (m >> 32)) : 32 - __clzsi2 ((uint32_t) m); }
static uint64_t dm (D a) { uint64_t m = ((D) (uint32_t) a << 32 | (uint32_t) (a >> 32)); return odd ((m & 0xFFFFFFFFFFFFFull) | (uint64_t) ((m >> 52 & 0x7FF) != 0) << 52); }
static uint64_t fm (F a) { return odd ((a & 0x7FFFFF) | (uint32_t) ((a << 1 >> 24) != 0) << 23); }
static int mlost (uint64_t a, uint64_t b, int p) { int w = wide (a) + wide (b); return w > p + 1 || (w == p + 1 && (a * b) >> p); }
static int dlost (uint64_t r, uint64_t b, uint64_t a) { return wide (r) + wide (b) > 64 || r * b != a; }
static int ilost (uint64_t m, int p) { return m >> p && odd (m) >> p; }
/* op: 0 a sum (LLVM's says itself), 1 a quotient, 2 a product */
static D odone (D r, D a, D b, int op)
{
  if (BIG ((uint32_t) r) || (op && ((uint32_t) r << 1 >> 21) < 2)) return imp___mwc_slowd (r, a, b, op);
  if (op) IXS (op == 1 ? dlost (dm (r), dm (b), dm (a)) : mlost (dm (a), dm (b), 53))
  return r;
}
static F ofdone (F r, F a, F b, int op)
{
  if (FBIG (r) || (op && (r << 1 >> 24) < 2)) return imp___mwc_slowf (r, a, b, op);
  if (op) IXS (op == 1 ? dlost (fm (r), fm (b), fm (a)) : mlost (fm (a), fm (b), 24))
  return r;
}
#define OD(n, p, q, v) D T(n) (D a, D b) { return odone (S(n) (a, b), p, q, v); }
#define OF(n, p, q, v) F T(n) (F a, F b) { return ofdone (S(n) (a, b), p, q, v); }
OD (_dadd, a, b, 0) OD (_dsub, a, b, 0) OD (_drsb, a, b, 0) OD (_dmul, a, b, 2) OD (_ddiv, a, b, 1) OD (_drdiv, b, a, 1)
OF (_fadd, a, b, 0) OF (_fsub, a, b, 0) OF (_frsb, a, b, 0) OF (_fmul, a, b, 2) OF (_fdiv, a, b, 1) OF (_frdiv, b, a, 1)
#define OC(n, m) int T(_d##n) (D a, D b) { int r = S(_d##n) (a, b); return NN (a, b) ? r : imp___mwc_slowc (a, b, r, m); } int T(_f##n) (F a, F b) { int r = S(_f##n) (a, b); return FNN (a, b) ? r : imp___mwc_slowcf (a, b, r, m); }
OC (eq, 0) OC (neq, 0) OC (gr, 1) OC (geq, 1) OC (ls, 1) OC (leq, 1)
static int frac (D a) { int x = (int) ((uint32_t) a << 1 >> 21) - 1075; uint64_t m = ((D) (uint32_t) a << 32 | (uint32_t) (a >> 32)) & 0xFFFFFFFFFFFFFull; if (x >= 0) return 0; if (x < -52) return ((uint32_t) a << 1 | (uint32_t) (a >> 32)) != 0; return ((m | 1ull << 52) << (64 + x)) != 0; }	/* isn't whole */
int T(_dfix) (D a) { int r = S(_dfix) (a); if (((uint32_t) a << 1 >> 21) >= 1023 + 31) { int v = imp___mwc_slowi (a, r, 0); if ((uint32_t) a << 1 >> 21 == 1023 + 31 && (uint32_t) a >> 31 && !(((uint32_t) a << 11 | (uint32_t) (a >> 32) >> 21) & 0x7FFFFFFF)) IXS (frac (a)) return v; } IXS (frac (a)) return r; }
unsigned T(_dfixu) (D a) { D k = 0x41E00000, v = S(_dadd) (S(_dsub) (a, k), k); if (((uint32_t) a >> 20) < 1023 + 32) { IXS (frac (v)) return S(_dfixu) (v); } { unsigned r = (unsigned) imp___mwc_slowi (a, 0, 1); if (((uint32_t) a << 1 >> 21) < 1023) IXS (frac (a)) return r; } }
int T(_ffix) (F a) { return (a << 1 >> 24) < 127 + 31 ? X___mwc_t_dfix (S(_f2d) (a)) : imp___mwc_slowif (a, S(_ffix) (a), 0); }
unsigned T(_ffixu) (F a) { D k = 0x41E00000, v = S(_dadd) (S(_dsub) (S(_f2d) (a), k), k); if ((a >> 23) < 127 + 32) { IXS (frac (v)) return S(_dfixu) (v); } { unsigned r = (unsigned) imp___mwc_slowif (a, 0, 1); if ((a << 1 >> 24) < 127) IXS (frac (S(_f2d) (a))) return r; } }
F T(_d2f) (D a) { F r = S(_d2f) (a); if (FBIG (r) || ((r << 1 >> 24) < 2 && ((uint32_t) a << 1 | (uint32_t) (a >> 32)))) imp___mwc_slowd (0, a, 0, 3); else IXS ((uint32_t) (a >> 32) & 0x1FFFFFFF) return r; }
F T(_fflt) (int a) { IXS (ilost (a < 0 ? 0u - (uint32_t) a : (uint32_t) a, 24)) return S(_fflt) (a); }
F T(_ffltu) (unsigned a) { IXS (ilost (a, 24)) return S(_ffltu) (a); }
D T(_ll_uto_d) (uint64_t v) { IXS (ilost (v, 53)) return S(_ll_uto_d) (v); }
D T(_ll_sto_d) (int64_t v) { IXS (ilost (v < 0 ? -(uint64_t) v : (uint64_t) v, 53)) return S(_ll_sto_d) (v); }
F T(_ll_uto_f) (uint64_t v) { IXS (ilost (v, 24)) return S(_ll_uto_f) (v); }
F T(_ll_sto_f) (int64_t v) { IXS (ilost (v < 0 ? -(uint64_t) v : (uint64_t) v, 24)) return S(_ll_sto_f) (v); }
uint64_t T(_ll_ufrom_d) (D a) { if ((uint32_t) a >> 20 >= 1023 + 63) imp___mwc_slowll (a, 1); if ((uint32_t) a >> 31) { if ((uint32_t) a << 1 >> 21 < 1023) IXS (frac (a)) return 0; } IXS ((uint32_t) a << 1 >> 21 < 2047 && frac (a)) return S(_ll_ufrom_d) (a); }
int64_t T(_ll_sfrom_d) (D a) { if ((uint32_t) a << 1 >> 21 >= 1023 + 63) imp___mwc_slowll (a, 0); IXS (frac (a)) return S(_ll_sfrom_d) (a); }
uint64_t T(_ll_ufrom_f) (F a) { return X___mwc_t_ll_ufrom_d (S(_f2d) (a)); }
int64_t T(_ll_sfrom_f) (F a) { return X___mwc_t_ll_sfrom_d (S(_f2d) (a)); }
#define OQ(n, r_) int T(_##n) (D a, D b) { int r = r_; return NN (a, b) ? r : imp___mwc_slowc (a, b, r, 0); }
OQ (isless, S(_dls) (a, b)) OQ (islessequal, S(_dleq) (a, b)) OQ (isgreater, S(_dgr) (a, b)) OQ (isgreaterequal, S(_dgeq) (a, b)) OQ (islessgreater, S(_islessgreater) (a, b)) OQ (isunordered, S(_isunordered) (a, b))

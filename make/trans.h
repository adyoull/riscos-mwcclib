/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* FPEmulator's LGN, LOG, EXP, POW, SIN, COS, TAN, ASN, ACS and ATN, step for step, from
   coresrc/s/transhw. Copyright (C) Advanced RISC Machines Limited, 1992-7 (now named ARM
   Limited), BSD licence (see LICENSE-FPEmulator). */
typedef struct { X x; int st; } R;	/* an answer rounded towards zero (or as FPEmulator does), st: there was more */
#define N3(a,b) mul (a, b, NEAR, f)
#define A3(a,b) add (a, b, NEAR, f)
#define S3(a,b) sub (a, b, NEAR, f)
#define D3(a,b) divi (a, b, NEAR, f)
static const X ONE = { 1ull << 63, 16383, 0 }, HALF = { 1ull << 63, 16382, 0 };
static const X EPS1 = K (3FFE, FFFFFFFF, FFFFFFFF), TM32 = { 1ull << 63, 16383 - 32, 0 };

static X poly2 (X x, const X *c, int n, u32 *f) { X r = *c++; while (--n) { r = N3 (r, x); r = A3 (r, *c++); } return N3 (r, x); }
static X poly4 (X x, const X *c, int n, u32 *f) { X r = A3 (x, *c++); while (--n) { r = N3 (r, x); r = A3 (r, *c++); } return r; }
static int reduce (X *x, const X *p, s32 *n, X *xn, u32 *f)
{
  u32 g = 0; X t = mul (*x, p[0], NEAR, &g); *n = fix (t, &g); if (g & (F_IV | F_OF)) return 0;
  *xn = flt (*n); *x = S3 (*x, N3 (*xn, p[1])); *x = S3 (*x, N3 (*xn, p[2])); return 1;
}

static const X LA[3] = { K (80003FFE, CA20AD9A, B5E946E9), K (00004003, 83125100, B57F6509), K (80004005, 803FF895, 9DACD228) },
  LB[3] = { K (80004004, 8EAC025B, 3E7076BB), K (00004007, 9C041FD0, A933EF60), K (80004008, C05FF4E0, 6C83BB96) },
  LN2[2] = { K (00003FFE, B17217F7, D1CF0000), K (00003FCD, F35793C0, 00000000) },
  SQH = K (00003FFE, B504F333, F9DE6484), LOGE = K (00003FFD, DE5BD8A9, 37287195);
static const u64 P10[] = { 0x8000000000000000ull, 0xA000000000000000ull, 0xC800000000000000ull, 0xFA00000000000000ull, 0x9C40000000000000ull, 0xC350000000000000ull, 0xF424000000000000ull, 0x9896800000000000ull, 0xBEBC200000000000ull, 0xEE6B280000000000ull,
  0x9502F90000000000ull, 0xBA43B74000000000ull, 0xE8D4A51000000000ull, 0x9184E72A00000000ull, 0xB5E620F480000000ull, 0xE35FA931A0000000ull, 0x8E1BC9BF04000000ull, 0xB1A2BC2EC5000000ull, 0xDE0B6B3A76400000ull, 0x8AC7230489E80000ull, 0xAD78EBC5AC620000ull, 0xD8D726B7177A8000ull, 0x878678326EAC9000ull, 0xA968163F0A57B400ull, 0xD3C21BCECCEDA100ull, 0x84595161401484A0ull, 0xA56FA5B99019A5C8ull, 0xCECB8F27F4200F3Aull };
/* x > 0. log10 if ten. ext: rounded to nearest in extended precision (what POW uses) */
static R lgn (X x, int ten, int ext, u32 *f)
{
  R a; s32 n = x.e - 16382; X f0, f1, f2, z, w, n0; a.st = 1;
  if (ten)
    { int k = (19 * (n + 1)) >> 6; if (k >= 0 && k < 28 && P10[k] == x.m && flt (k).m >= 0)
	{ /* 10^k has exponent floor (k * log2 (10)) */ int e = (k * 1701) >> 9; if (x.e - 16383 == e) { a.x = flt (k); a.st = 0; return a; } } }
  else if (n == 1 && x.m == 1ull << 63) { a.x.m = 0; a.x.e = 0; a.x.s = 0; a.st = 0; return a; }
  f0 = x; f0.e = 16382;
  if (cmp (f0, SQH) <= 0) { n--; f0 = S3 (f0, HALF); f1 = A3 (N3 (f0, HALF), HALF); }
  else { f1 = A3 (N3 (f0, HALF), HALF); f0 = S3 (f0, ONE); }
  z = D3 (f0, f1); w = N3 (z, z);
  f2 = poly2 (w, LA, 3, f); f2 = D3 (f2, poly4 (w, LB, 3, f));
  f1 = A3 (N3 (f2, z), z);
  if (!n) { if (!ten) { if (ext) { a.x = f1; return a; } a.x = add (mul (f2, z, ZERO, f), z, ZERO, f); return a; } }
  else
    {
      X c, d, e;
      n0 = flt (n); c = N3 (LN2[0], n0); d = N3 (LN2[1], n0);
      f0 = A3 (f1, c); e = S3 (f0, c); e = S3 (e, f1);
      e = A3 (e, d); f1 = A3 (f0, e);
      if (!ten) { if (ext) { a.x = f1; return a; } a.x = add (f0, e, ZERO, f); return a; }
    }
  a.x = mul (LOGE, f1, ZERO, f); return a;
}

static const X ER[3] = { K (00003FFF, B8AA3B29, 5C17F0BC), K (00003FFE, B1800000, 00000000), K (80003FF2, DE8082E3, 08654362) },
  EP[2] = { K (00003FF1, 845A2157, 3490F106), K (00003FF8, F83A5F91, 50952C99) },
  EQ[3] = { K (00003FEB, C99B1867, 2822A93E), K (00003FF5, A57862E1, 46A6FB39), K (00003FFB, E8B9428E, FECFF592) }, EM66 = { 1ull << 63, 16383 - 66, 0 };
static R massive (int neg) { R a; a.x = ONE; a.x.e = neg ? -0x100000 : 0x100000; a.st = 1; return a; }
/* x isn't zero */
static R expx (X x, u32 *f)
{
  R a; s32 n; X xn, z, q, p, ab; int s = x.s; a.st = 1;
  if (!reduce (&x, ER, &n, &xn, f) || n < -65536 || n > 65535) return massive (s);
  ab = x; ab.s = 0;
  if (cmp (ab, EM66) < 0) { if (x.m && x.s) { a.x = EPS1; a.x.e--; } else a.x = HALF; }
  else
    {
      z = N3 (x, x); q = A3 (poly2 (z, EQ, 3, f), ONE); p = N3 (A3 (poly2 (z, EP, 2, f), HALF), x);
      a.x = add (D3 (p, S3 (q, p)), HALF, ZERO, f);
    }
  a.x.e += n + 1; return a;
}

/* x > 0, x isn't 1, y isn't 0, both finite */
static R powx (X x, X y, u32 *f)
{
  X t, r; u32 g = 0; R a; X m16 = { 1ull << 63, 16383 + 16, 0 }, ay = y; ay.s = 0;
  if (y.e >= 16383 && cmp (ay, m16) < 0 && !(y.m << (y.e - 16383 + 1)))
    {
      u32 n = (u32) (y.m >> (63 - (y.e - 16383))), b = 1u << 15; X q;
      while (!(n & b)) b >>= 1;
      r = ONE;
      while (b >>= 1) { r = mul (r, r, NEAR, &g); if (n & (b << 1)) r = y.s ? divi (r, x, NEAR, &g) : mul (r, x, NEAR, &g); }
      q = mul (r, r, NEAR, &g);
      if (!(n & 1)) r = mul (r, r, ZERO, &g); else r = y.s ? divi (q, x, ZERO, &g) : mul (q, x, ZERO, &g);
      if (n & 1) (void) (y.s ? divi (q, x, NEAR, &g) : mul (q, x, NEAR, &g));
      if (!(g & (F_OF | F_UF))) { a.x = r; a.st = !!(g & F_IX); return a; }
    }
  t = N3 (lgn (x, 0, 1, f).x, y);	/* can't leave the range: |log x| is under 746 and at least 2^-53 */
  return expx (t, f);
}

static const X SR[3] = { K (00003FFD, A2F9836E, 4E44152A), K (00004000, C9100000, 00000000), K (80003FEE, 95777A5C, F72CECE6) },
  SP[8] = { K (00003FCE, C407FB4C, 9EFCA5FE), K (80003FD6, D72106E0, 424CDF56), K (00003FDE, B091E343, 56A17FA8), K (80003FE5, D7322A5A, EE055B44),
    K (00003FEC, B8EF1D29, 27831824), K (80003FF2, D00D00D0, 09F0D114), K (00003FF8, 88888888, 88858061), K (80003FFC, AAAAAAAA, AAAAA603) },
  PI2 = K (00003FFF, C90FDAA2, 2168C235);
/* x isn't zero. 0 if it's too big */
static int sincos (X x, int c, R *a, u32 *f)
{
  s32 n; X xn, p; int s = x.s;
  x.s = 0; if (c) { x = A3 (x, PI2); s = 0; }
  if (!reduce (&x, SR, &n, &xn, f)) return 0;
  s ^= n & 1; if (x.m && x.s) { x.s = 0; s ^= 1; } if (!x.m) x.s = 0;
  a->st = 1;
  if (cmp (x, TM32) < 0) a->x = mul (x, EPS1, ZERO, f);
  else { p = poly2 (N3 (x, x), SP, 8, f); a->x = add (mul (p, x, MINUS, f), x, MINUS, f); }
  a->x.s = s; return 1;
}

static const X TR[3] = { K (00003FFE, A2F9836E, 4E44152A), K (00003FFF, C9100000, 00000000), K (80003FED, 95777A5C, F72CECE6) },
  TP[3] = { K (80003FEF, 95D5B975, 16391DA8), K (00003FF6, E0741531, DD56F650), K (80003FFC, 8895AF2A, 6847FCD5) },
  TQ[4] = { K (00003FEA, 85BBA783, B3C748A9), K (80003FF3, A37B24C8, 4A42092E), K (00003FF9, D23CF50B, F10ACA84), K (80003FFD, EEF5823F, DECEA969) };
static int tanx (X x, R *a, u32 *f)
{
  s32 n; X xn, g, p, q, ab;
  if (!reduce (&x, TR, &n, &xn, f)) return 0;
  a->st = 1; ab = x; ab.s = 0;
  if (cmp (ab, TM32) < 0) { a->x = n & 1 ? mul (divi (ONE, neg (x), NEAR, f), EPS1, ZERO, f) : x; return 1; }
  g = N3 (x, x); p = N3 (x, A3 (poly2 (g, TP, 3, f), ONE)); q = A3 (poly2 (g, TQ, 4, f), ONE);
  a->x = n & 1 ? divi (q, neg (p), MINUS, f) : divi (p, q, MINUS, f); return 1;
}

static const X AP[5] = { K (80003FFE, B25DEDAF, 30F3242C), K (00004002, A270BB27, 61C93957), K (80004004, 9EC1654D, 36D4F820), K (00004004, E4D539B0, 56A451AD), K (80004003, DAF2AD41, D05311C4) },
  AQ[5] = { K (80004003, BE974377, CC30F9E6), K (00004006, 96F3E4B2, C8E37CBC), K (80004007, BEEE77E2, B5423CF3), K (00004007, D0927880, F5C2170B), K (80004006, A43601F1, 5C3E6196) },
  PIO2[2] = { K (00003FFF, C90FDAA2, 2168C234), K (00003FBF, C4C68000, 00000000) }, PI1[2] = { K (00004000, C90FDAA2, 2168C234), K (00003FC0, C4C68000, 00000000) };
static X addconst (X v, const X *c, u32 *f)
{
  X a = A3 (v, c[0]), e = S3 (a, c[0]); e = S3 (e, v); e = A3 (e, c[1]); return add (a, e, ZERO, f);
}
/* 0 if x is over 1. x isn't 0 for ASN */
static int asnacs (X x, int c, R *a, u32 *f)
{
  int s = x.s && x.m, neg1, k, last; X g, p; a->st = 1; x.s = 0;	/* k: 0, or pi/2, or pi */
  if (cmp (x, HALF) >= 0)
    {
      k = cmp (x, ONE); if (k > 0) return 0;
      if (!k && c && !s) { a->x.m = 0; a->x.e = 0; a->x.s = 0; a->st = 0; return 1; }
      if (!c) { neg1 = 1; k = 1; last = s; } else if (s) { neg1 = 1; k = 2; last = 0; } else { neg1 = 0; k = 0; last = 0; }
      g = N3 (S3 (ONE, x), HALF); x = sqrtx (g, NEAR, f); x = A3 (x, x);
    }
  else
    {
      if (!c) { neg1 = 0; k = 0; last = s; } else { neg1 = !s; k = 1; last = 0; }
      if (cmp (x, TM32) < 0)
	{ if (neg1) x = neg (x); a->x = k ? addconst (x, PIO2, f) : x; if (last) a->x.s ^= 1; return 1; }
      g = N3 (x, x);
    }
  p = D3 (poly2 (g, AP, 5, f), poly4 (g, AQ, 5, f)); if (neg1) x = neg (x);
  if (k) a->x = addconst (A3 (N3 (p, x), x), k == 1 ? PIO2 : PI1, f);
  else a->x = add (mul (p, x, ZERO, f), x, ZERO, f);
  if (last) a->x.s ^= 1; return 1;
}

static const X NP[4] = { K (80003FFE, D66BD6CD, 8C3DE934), K (80004002, 87E9FAE4, 6B531A29), K (80004003, A40BFDCF, 15E65691), K (80004002, DB053288, 30E70EB4) },
  NQ[4] = { K (00004002, F0624F0A, 56388310), K (00004004, EE505190, 6D1EB4E8), K (00004005, AC509020, 5B6D243B), K (00004004, A443E5E6, 24AD4B90) },
  TS3 = K (00003FFD, 8930A2F4, F66AB18A),
  P6[7][2] = { { K (00003FFE, 860A91C1, 6B9B2C23), K (00003FBC, B766AAAA, AAAAAAAB) }, { K (00003FFF, 860A91C1, 6B9B2C23), K (00003FBD, B766AAAA, AAAAAAAB) }, { K (00003FFF, C90FDAA2, 2168C234), K (00003FBF, C4C68000, 00000000) },
    { K (00003FFF, C90FDAA2, 2168C234), K (00003FBF, C4C68000, 00000000) }, { K (00004000, 860A91C1, 6B9B2C23), K (00003FBE, B766AAAA, AAAAAAAB) }, { K (00004000, A78D3631, C681F72B), K (00003FC0, D6ECD555, 55555555) }, { K (00004000, C90FDAA2, 2168C234), K (00003FC0, C4C68000, 00000000) } };
/* x >= 0, or inf: infinite. s: the answer's sign; k: which multiple of pi/6 to add (7 for POL with a negative first operand) */
static R atnpol (X x, int inf, int s, int k, u32 *f)
{
  R a; X g, p, v, two = ONE; two.e++; a.st = 1;
  if (inf) { x.m = 0; x.e = 0; x.s = 0; k ^= 3; } else if (cmp (x, ONE) > 0) { x = D3 (ONE, x); k ^= 3; }
  if (cmp (x, TS3) > 0)
    {
      p = A3 (S3 (N3 (x, S3 (ONE, TS3)), ONE), x);
      x = D3 (p, A3 (S3 (two, TS3), x)); k ^= 1;
    }
  g = x; g.s = 0; p = g;
  if (cmp (g, TM32) < 0) { if (!k) { a.x = mul (EPS1, x, ZERO, f); a.x.s = s; return a; } v = x; }
  else { g = N3 (x, x); p = D3 (poly2 (g, NP, 4, f), poly4 (g, NQ, 4, f)); v = A3 (N3 (p, x), x); }
  if (k & 2) v = neg (v);
  if (k) a.x = addconst (v, P6[k - 1], f); else a.x = add (mul (p, x, ZERO, f), x, ZERO, f);
  a.x.s ^= s; return a;
}
static R atn (X x, int inf, u32 *f) { int s = x.s; x.s = 0; return atnpol (x, inf, s, 0, f); }

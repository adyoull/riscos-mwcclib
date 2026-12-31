/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* CLib's sums with complex numbers, for -DMWC_FPA: its s.cxsupport (RISC_OSLib: Copyright (C) Acorn Computers Ltd. 2005,
   Apache licence 2.0, see LICENSE-RISC_OSLib), instruction by instruction, in FPA's extended precision.
   Changed for MWCCLib by Andrew Youll, December 2026: in whole numbers. */
typedef struct { X x; int k; } V;		/* k: 0 a number, 1 infinite, 2 not a number (x.s: its sign, x.m: a double's bits) */
static V vin (u32 *p, u32 *f)			/* a double, as MVFD */
{
  V v; u64 b = (u64) p[0] << 32 | p[1];
  if (ISNAN (b) || ISINF (b)) { v.k = ISINF (b) ? 1 : 2; v.x.m = q (b) & ~SGN; v.x.e = 0; v.x.s = b >> 63; if (ISSN (b)) *f |= F_IV; return v; }
  v.x = fromd (b); v.k = 0; return v;
}
static void vout (u32 *p, V v, int sgl, u32 *f)
{
  u64 b; R r; r.x = v.x; r.st = 0;
  b = v.k ? (u64) v.x.s << 63 | (v.k == 1 ? DINF : sgl ? v.x.m & ~0x1FFFFFFFull : v.x.m) : tod (r, sgl, f);
  p[0] = b >> 32; p[1] = b;
}
static V num (int k, u64 m, int e, u32 s) { V v; v.k = k; v.x.m = m; v.x.e = e; v.x.s = s; return v; }
#define VNAN(n,s) num (2, WHY (n), 0, s)	/* (FPEmulator's number for the reason) */
#define VINF(s) num (1, 0, 0, s)
#define VZERO(s) num (0, 0, 0, s)
#define VONE(s) num (0, SGN, 16383, s)
#define VHALF num (0, SGN, 16382, 0)
static V vmul (V a, V b, u32 *f)
{
  if (a.k == 2) return a;
  if (b.k == 2) return b;
  if (a.k || b.k) { if ((!a.k && !a.x.m) || (!b.k && !b.x.m)) { *f |= F_IV; return VNAN (a.k ? 5 : 6, a.x.s ^ b.x.s); } return VINF (a.x.s ^ b.x.s); }
  a.x = mul (a.x, b.x, NEAR, f); return a;
}
static V vadd (V a, V b, u32 *f)
{
  if (a.k == 2) return a;
  if (b.k == 2) return b;
  if (a.k) { if (b.k && a.x.s != b.x.s) { *f |= F_IV; return VNAN (4, 0); } return a; }
  if (b.k) return b;
  a.x = add (a.x, b.x, NEAR, f); return a;
}
static V vneg (V a) { a.x.s ^= 1; return a; }
static V vsub (V a, V b, u32 *f) { return vadd (a, b.k == 2 ? b : vneg (b), f); }
static V vdiv (V a, V b, u32 *f)
{
  if (a.k == 2) return a;
  if (b.k == 2) return b;
  if (a.k) { if (b.k) { *f |= F_IV; return VNAN (8, a.x.s ^ b.x.s); } return VINF (a.x.s ^ b.x.s); }
  if (b.k) return VZERO (a.x.s ^ b.x.s);
  if (!b.x.m) { if (!a.x.m) { *f |= F_IV; return VNAN (7, a.x.s ^ b.x.s); } *f |= F_DZ; return VINF (a.x.s ^ b.x.s); }
  a.x = divi (a.x, b.x, NEAR, f); return a;
}
static V vsqt (V a, u32 *f)
{
  if (a.k == 2 || (!a.k && !a.x.m)) return a;
  if (a.x.s) { *f |= F_IV; return VNAN (0x0B, 1); }
  if (!a.k) a.x = sqrtx (a.x, NEAR, f);
  return a;
}
static V box (V a) { return a.k == 1 ? VONE (a.x.s) : VZERO (a.x.s); }
static V flat (V a) { return a.k == 2 ? VZERO (a.x.s) : a; }
#define FIN(a) ((a).k == 0)

/* v: a, b, c, d in, as doubles; the answer in the first two. sgl: it's to be a float complex */
static void vcross (V a, V b, V c, V d, V *x, V *y, int conj, u32 *f)	/* (a + ib)(c + id), or (a + ib)(c - id) */
{
  V p = vmul (a, c, f), q = vmul (b, d, f), r = vmul (b, c, f), s = vmul (a, d, f);
  *x = conj ? vadd (p, q, f) : vsub (p, q, f); *y = conj ? vsub (r, s, f) : vadd (r, s, f);
}
void X_(cx_mul) (u32 *v, int sgl)
{
  u32 f = 0; V a = vin (v, &f), b = vin (v + 2, &f), c = vin (v + 4, &f), d = vin (v + 6, &f), x, y; int again = 0;
  vcross (a, b, c, d, &x, &y, 0, &f);
  if (x.k == 2 && y.k == 2)
    {
      if (a.k == 1 || b.k == 1) { a = box (a); b = box (b); c = flat (c); d = flat (d); again = 1; }
      if (c.k == 1 || d.k == 1) { c = box (c); d = box (d); a = flat (a); b = flat (b); again = 1; }
      if (again) { vcross (a, b, c, d, &x, &y, 0, &f); x = vmul (x, VINF (0), &f); y = vmul (y, VINF (0), &f); }
    }
  vout (v, x, sgl, &f); vout (v + 2, y, sgl, &f);
  if (f) imp___mwc_fpraise (f);
}
void X_(cx_div) (u32 *v, int sgl)
{
  u32 f = 0; V a = vin (v, &f), b = vin (v + 2, &f), c = vin (v + 4, &f), d = vin (v + 6, &f), x, y, q;
  q = vadd (vmul (c, c, &f), vmul (d, d, &f), &f);
  vcross (a, b, c, d, &x, &y, 1, &f); x = vdiv (x, q, &f); y = vdiv (y, q, &f);
  if (x.k == 2 && y.k == 2)
    {
      if (FIN (q) && !q.x.m && !(a.k == 2 && b.k == 2)) { V i = VINF (a.x.s); y = vmul (i, b, &f); x = vmul (i, a, &f); }
      else if ((a.k == 1 || b.k == 1) && FIN (c) && FIN (d))
	{ vcross (box (a), box (b), c, d, &x, &y, 1, &f); x = vmul (x, VINF (0), &f); y = vmul (y, VINF (0), &f); }
      else if ((c.k == 1 || d.k == 1) && FIN (a) && FIN (b))
	{ vcross (a, b, box (c), box (d), &x, &y, 1, &f); x = vmul (x, VZERO (0), &f); y = vmul (y, VZERO (0), &f); }
      else x = d;	/* (CLib loses x here, and gives back d) */
    }
  vout (v, x, sgl, &f); vout (v + 2, y, sgl, &f);
  if (f) imp___mwc_fpraise (f);
}
/* log |z| */
void X_(cx_logabs) (u32 *v, int sgl)
{
  u32 f = 0, g = 0; V a = vin (v, &f), b = vin (v + 2, &f), t; R r; u64 w;
  a.x.s = b.x.s = 0; (void) sgl;
  if (a.k == 2 || b.k == 2) { vout (v, a.k == 1 || b.k == 1 ? VINF (0) : a.k == 2 ? a : b, 0, &f); if (f) imp___mwc_fpraise (f); return; }
  t = vadd (vmul (a, a, &f), vmul (b, b, &f), &f);
  if (t.k || !t.x.m) { if (!t.k) f |= F_DZ; vout (v, VINF (!t.k), 0, &f); if (f) imp___mwc_fpraise (f); return; }
  w = tod (lgn (t.x, 0, 0, &g), 0, &f);
  if (w << 1) { r.x = fromd (w); r.x.e--; r.st = 0; w = tod (r, 0, &f); }
  v[0] = w >> 32; v[1] = w; if (f) imp___mwc_fpraise (f);
}
void X_(cx_sqrt) (u32 *v, int sgl)
{
  u32 f = 0; V x = vin (v, &f), y = vin (v + 2, &f), w, a; int neg = 0;
  if (y.k == 2)
    {
      y.x.m = ((u64) v[2] << 32 | v[3]) & ~SGN;	/* (nothing quietens it) */
      if (x.k == 1) { if (x.x.s) { x = y; x.x.s = 0; y = VINF (y.x.s); } }
      else { x = y; x.x.s = 0; }
    }
  else if (!y.k && !y.x.m)
    {
      if (x.k == 2) { y = x; y.x.m = ((u64) v[0] << 32 | v[1]) & ~SGN; }
      else if (!x.k && !x.x.m) x.x.s = 0;
      else if (x.x.s) { u32 s = y.x.s; y = vsqt (vneg (x), &f); y.x.s = s; x = VZERO (0); }
      else x = vsqt (x, &f);
    }
  else
    {
      if (y.x.s) { neg = 1; y.x.s = 0; }
      if (y.k) x = y;
      else
	{
	  w = vsqt (vadd (vmul (x, x, &f), vmul (y, y, &f), &f), &f);
	  a = x; a.x.s = 0; w = vsqt (vmul (vadd (a, w, &f), VHALF, &f), &f);
	  a = vmul (vdiv (y, w, &f), VHALF, &f);
	  if (x.k != 2 && x.x.s && (x.k || x.x.m)) { x = a; y = w; } else { x = w; y = a; }
	}
      if (neg) y.x.s ^= 1;
    }
  vout (v, x, sgl, &f); vout (v + 2, y, sgl, &f);
  if (f) imp___mwc_fpraise (f);
}
/* the angle of (x, y): v is y, x */
static u64 xpol (u64 y, u64 x, int sgl, u32 *f)
{
  u32 g = 0; X a, b, r; int inf = 0, k = 0, s;
  if (ISSN (x) || ISSN (y)) *f |= F_IV;
  if (ISNAN (x)) return q (x);
  if (ISNAN (y)) return q (y);
  if ((x << 1) == (y << 1)) { x = (x & SGN) | 0x3FF0000000000000ull; if (y << 1) y = (y & SGN) | 0x3FF0000000000000ull; }
  a = fromd (x); b = fromd (y); s = b.s;
  if (!(y << 1) && !(x >> 63)) return y;
  if (a.s) k = 7;
  a.s = b.s = 0;
  if (!a.m || ISINF (y)) { inf = 1; r = ONE; } else if (!b.m || ISINF (x)) { r = b; r.m = 0; r.e = 0; if (!k) { *f |= F_IX; return (u64) s << 63; } } else r = divi (b, a, NEAR, &g);
  return tod (atnpol (r, inf, s, k, &g), sgl, f);
}
void X_(cx_pol) (u32 *v, int sgl)
{
  u32 f = 0; u64 r = xpol ((u64) v[0] << 32 | v[1], (u64) v[2] << 32 | v[3], sgl, &f);
  v[0] = r >> 32; v[1] = r; if (f) imp___mwc_fpraise (f);
}

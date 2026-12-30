/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* STFP and LDFP, step by step as FPEmulator does them (its coresrc/s/ldst: BSD licence, see
   LICENSE-FPEmulator. Copyright (C) Advanced RISC Machines Limited, 1992-7,
   now named ARM Limited), so that printf and strtod give FPA's digits: right to 16 or 17, not always beyond. */
static const X tens[28] = {	/* 10^0 to 10^27: all exact */
  K(3FFF,80000000,00000000), K(4002,A0000000,00000000), K(4005,C8000000,00000000), K(4008,FA000000,00000000),
  K(400C,9C400000,00000000), K(400F,C3500000,00000000), K(4012,F4240000,00000000), K(4016,98968000,00000000),
  K(4019,BEBC2000,00000000), K(401C,EE6B2800,00000000), K(4020,9502F900,00000000), K(4023,BA43B740,00000000),
  K(4026,E8D4A510,00000000), K(402A,9184E72A,00000000), K(402D,B5E620F4,80000000), K(4030,E35FA931,A0000000),
  K(4034,8E1BC9BF,04000000), K(4037,B1A2BC2E,C5000000), K(403A,DE0B6B3A,76400000), K(403E,8AC72304,89E80000),
  K(4041,AD78EBC5,AC620000), K(4044,D8D726B7,177A8000), K(4048,87867832,6EAC9000), K(404B,A968163F,0A57B400),
  K(404E,D3C21BCE,CCEDA100), K(4052,84595161,401484A0), K(4055,A56FA5B9,9019A5C8), K(4058,CECB8F27,F4200F3A) };
static X ten_to (int n, u32 *f)
{
  int m = n, s = 0; X r;
  while (m >= 28) { m >>= 1; s++; }
  for (r = tens[m]; s >= 1; s--) { r = mul (r, r, NEAR, f); if (n >> (s - 1) & 1) r = mul (r, tens[1], NEAR, f); }
  return r;
}
/* a double that isn't zero, infinite or a NaN. p: as STFP. Returns whether it's inexact */
static int to_packed (u64 b, u32 *p)
{
  X v = fromd (b), t; u32 f = 0, lo, d[17]; int r = v.e - 16382, x = (r * (r > 0 ? 78914 : 78913)) >> 18, n = x < 0 ? -x : x, i, sh; u64 m;
  v.s = 0;
  if (n)
    {
      if (n >= 28)
	{
	  t = ten_to (n >> 1, &f); v = x > 0 ? divi (v, t, NEAR, &f) : mul (v, t, NEAR, &f);
	  if (n & 1) t = mul (t, tens[1], NEAR, &f);
	}
      else t = tens[n];
      v = x > 0 ? divi (v, t, NEAR, &f) : mul (v, t, NEAR, &f);
    }
  /* 4 bits of whole number, 92 of fraction */
  sh = 16383 + 3 - v.e; m = v.m >> sh; lo = sh ? (u32) v.m << (32 - sh) : 0;
  for (i = 0; i < 17; )
    {
      if (i || !(m >> 60))
	{ u64 l = (u64) lo * 10, a = (m & 0xFFFFFFFFu) * 10 + (l >> 32), h = (m >> 32) * 10 + (a >> 32); if (!i) x--; lo = (u32) l; m = h << 32 | (u32) a; }
      d[i++] = (u32) (m >> 60); m &= ~0ull >> 4;
    }
  f = (f & F_IX) || m || lo;
  if (m >> 59 && ((m << 5) || (d[16] & 1)))
    {
      for (i = 16; i >= 0 && d[i] == 9; i--) d[i] = 0;
      if (i >= 0) d[i]++; else { d[0] = 1; x++; }
    }
  p[0] = (u32) (b >> 63) << 31; if (x < 0) { p[0] |= 0x40000000; x = -x; }
  for (i = 24, n = 1000; i >= 12; i -= 4) { while (x >= n) { x -= n; p[0] += 1u << i; } n = n == 1000 ? 100 : n == 100 ? 10 : 1; }
  p[0] |= d[0] << 8 | d[1] << 4 | d[2]; p[1] = p[2] = 0;
  for (i = 0; i < 8; i++) p[1] |= d[3 + i] << (28 - 4 * i);
  for (i = 0; i < 6; i++) p[2] |= d[11 + i] << (28 - 4 * i);
  return f != 0;
}
/* n digits (characters, the first not '0'), 0.ddd * 10^x, as rd_real and _ldfp in CLib: only 19 of them
   count. *range: 1 too big, 2 too small (the answer is still what's left of it), 3 much too small */
static u64 from_digits (const char *s, int n, int x, int *range)
{
  u64 m = 0, r; int i, k; u32 f = 0, g = 0; X v; R a;
  *range = 0;
  if (n <= 0) return 0;
  k = (int) ((u32) x - 1);		/* (it can have wrapped, as CLib's does) */
  if (k < -999) { *range = 3; return 0; }
  if (k > 999) { *range = 1; return DHUGE; }
  for (i = 0; i < 19; i++) m = m * 10 + (i < n ? (u32) (s[i] - '0') : 0);
  k = clz64 (m); v.m = m << k; v.e = 16383 + 63 - k; v.s = 0; x -= 19;
  if (x > 0) v = mul (v, ten_to (x, &f), NEAR, &f); else if (x < 0) v = divi (v, ten_to (-x, &f), NEAR, &f);
  a.x = v; a.st = 0; r = tod (a, 0, &g);
  if (g & F_OF) { *range = 1; return DHUGE; }
  if (g & F_UF) *range = 2;
  return r;
}

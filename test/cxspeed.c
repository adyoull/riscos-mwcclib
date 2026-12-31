/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* How long complex sums and functions take: cxspeed [N], N times fewer of each */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <complex.h>
int main (int argc, char **argv)
{
  int i, n, d = argc > 1 ? atoi (argv[1]) : 1; clock_t t; double complex z = CMPLX (0.3, 0.4), w = CMPLX (1.0001, 0.0002), s;
#define T(name, e) t = clock (); s = z; for (i = 0; i < n; i++) s = e; t = clock () - t; printf (name " %.0f ns  (%.17g %.17g)\n", t * (1e9 / CLOCKS_PER_SEC) / n, creal (s), cimag (s));
  n = 1000000 / d; T ("multiply", s * w) T ("divide", s / w)
  n = 200000 / d; T ("csqrt", csqrt (s) + z) T ("clog", clog (s) + 2) T ("cexp", cexp (s) * 0.3) T ("casin", casin (s) * 0.5)
  return 0;
}

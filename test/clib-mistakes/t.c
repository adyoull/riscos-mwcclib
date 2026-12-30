/* Copyright (c) 2026 Andrew Youll. MIT licence. CLib 6.23's mistakes: the same line from each build */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <fenv.h>
#include <complex.h>
static volatile double inf, nan_, z0; static double V (double x) { volatile double v = x; return v; }
static float W (double x) { volatile float v = (float) x; return v; }
#define P(e) do { feclearexcept (FE_ALL_EXCEPT); printf ("%s = %.17g\n", #e, (double) (e)); fflush (stdout); } while (0)
#define L(e) do { printf ("%s = %lld\n", #e, (long long) (e)); fflush (stdout); } while (0)
#define C(e) do { double complex q = (e); printf ("%s = %.6f %.6f\n", #e, creal (q), cimag (q)); fflush (stdout); } while (0)
int main (void)
{
  fenv_t env; int q; double ip; char *e; feholdexcept (&env);
  inf = V (1e300); inf = inf * inf; nan_ = inf - inf; 
  P (log2f (W (1))); P (log2f (W (8))); P (log2f (W (10))); P (log2 (V (8)));
  C (catan (CMPLX (V (1), V (1)))); C (catan (CMPLX (V (0.5), V (0)))); C (catan (CMPLX (V (1), V (-1)))); C (catanh (CMPLX (V (-1), V (-1)))); C (catanh (CMPLX (V (1), V (1))));
  printf ("1e18 %%.20g = %.20g\n", V (1e18)); printf ("70837978493230531000 %%.20g = %.20g\n", V (70837978493230531000.0)); printf ("1e18 %%.17g = %.17g\n", V (1e18));
  q = 99; P (remquo (V (1), V (1e10), &q)); L (q); q = 99; P (remquo (V (1), V (1e30), &q)); L (q); q = 99; P (remquo (V (7), V (2), &q)); L (q);
  L (llrintf (W (-0.7))); L (llroundf (W (-0.5))); L (llroundf (W (-0.7))); L (llrintf (W (-2)));
  P (atan2 (V (2), inf)); P (atan2 (V (0), V (0))); P (atan2 (V (-1e-300), V (1e300)));
  P (pow (V (1), inf)); P (pow (V (-1), inf)); P (sqrt (V (-1))); P (log (V (-1))); P (acos (V (2))); P (asin (V (2)));
  P (sin (V (1e10))); P (cos (V (1e10))); P (tan (V (1e10))); P (sin (V (4e9))); P (sinf (W (1e10)));
  P (tgamma (V (0.9999999999999993))); P (lgamma (V (0.9999999999999993)));
  P (round (V (4503599627370497.0))); P (roundf (W (8388609)));
  P (strtod ("1e", &e)); P (modf (nan_, &ip)); P (fmod (V (1e-310), V (3e-311))); P (erf (V (1e-20))); P (exp (V (1000)));
  printf ("%%a 2^53-1 = %a\n", V (9007199254740991.0)); P (erfc (V (3))); P (tgamma (V (0.5)));
  P (atan2 (V (-1e-200), V (-1e200))); C (cproj (CMPLX (inf, V (-1)))); q = 99; P (remquof (W (1), W (1e10), &q)); L (q);
  C ((double complex) catanf (CMPLXF (1, 1))); C ((double complex) catanhf (CMPLXF (-1, -1))); C ((double complex) catanl (CMPLXL (1, 1))); C ((double complex) catanhl (CMPLXL (-1, -1)));
  { int i, bad = 0; char s[256]; for (i = 0; i < 300; i++) { double d = 1 + i / 317.0 + 1.0 / 4503599627370496.0, b; memset (s, 0, 64); sprintf (s, "%.50g %a", d, d); b = strtod (strchr (s, ' ') + 1, 0); sprintf (s, "%a", d); if (strtod (s, 0) != d) bad++; } printf ("%%a wrong, of 300 = %d\n", bad); }
  printf ("cproj sign = %d\n", signbit (cimag (cproj (CMPLX (inf, V (-1))))) != 0);
  return 0;
}

/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* trans.h and api.h against what fparef wrote on real FPA */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../ext.h"
#include "../trans.h"
#include "../api.h"
static u32 fz;
int main (int c, char **v)
{
  static const char *nm[] = { "exp", "log", "log10", "pow", "sin", "cos", "tan", "asin", "acos", "atan" }; FILE *f = fopen (v[1], "rb"); u32 q[8]; long bad[10] = { 0 }, be[10] = { 0 }, n[10] = { 0 }; int k, er, show = c > 2 ? atoi (v[2]) : 4;
  while (fread (q, 4, 8, f) == 8)
    {
      u64 x = (u64) q[1] << 32 | q[2], y = (u64) q[3] << 32 | q[4], e = (u64) q[5] << 32 | q[6], r; er = 0; n[k = q[0]]++;
      switch (k) { case 0: r = c_exp (x, &er); break; case 1: r = c_log (x, 0, &er, &fz); break; case 2: r = c_log (x, 1, &er, &fz); break; case 3: r = c_pow (x, y, &er); break;
	case 4: r = c_sin (x, 0, &er); break; case 5: r = c_sin (x, 1, &er); break; case 6: r = c_tan (x, &er); break; case 7: r = c_asin (x, 0, &er); break; case 8: r = c_asin (x, 1, &er); break; default: r = c_atan (x, &fz); }
      if (r != e || er != q[7])
	{ double a, b, p, s; memcpy (&a, &r, 8); memcpy (&b, &e, 8); memcpy (&p, &x, 8); memcpy (&s, &y, 8); if (r != e) bad[k]++; else be[k]++; if (bad[k] + be[k] <= show) printf ("%s (%.17g, %.17g) = %.17g errno %d; FPA %.17g errno %d  [%016llx]\n", nm[k], p, s, a, er, b, q[7], e); }
    }
  for (k = 0; k < 10; k++) printf ("%-6s %ld: %ld answers, %ld errnos differ\n", nm[k], n[k], bad[k], be[k]); return 0;
}

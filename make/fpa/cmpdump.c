/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
#include <stdio.h>
#include <string.h>
#include "../ext.h"
#include "../trans.h"
#include "../api.h"
#define N 9600
static u64 B (double d) { u64 b; memcpy (&b, &d, 8); return b; }
static u32 fz;
int main (int c, char **v)
{
  static const char *nm[] = { "exp", "log", "log10", "pow", "sin", "cos", "tan", "asin", "acos", "atan" }; int g0 = atoi (v[2]), k, i, er; FILE *f = fopen (v[1], "rb"); u32 w[2];
  fseek (f, (long) g0 * N * 8, 0);
  for (k = 0; k < 10; k++)
    {
      int bad = 0;
      for (i = 0; i < N; i++)
	{
	  double X = (i - N / 2) * 0.01303 + 0.0001, Y = 0.013 + (i * 7919 % N) * 0.0171; u64 r, e;
	  fread (w, 4, 2, f); e = (u64) w[0] << 32 | w[1];
	  switch (k) { case 0: r = c_exp (B (X / 8), &er); break; case 1: r = c_log (B (Y), 0, &er, &fz); break; case 2: r = c_log (B (Y), 1, &er, &fz); break; case 3: r = c_pow (B (Y), B (X / 16), &er); break;
	    case 4: r = c_sin (B (X), 0, &er); break; case 5: r = c_sin (B (X), 1, &er); break; case 6: r = c_tan (B (X), &er); break; case 7: r = c_asin (B (X / 64), 0, &er); break; case 8: r = c_asin (B (X / 64), 1, &er); break; default: r = c_atan (B (X), &fz); }
	  if (r != e) { double a, b; if (!bad++) { memcpy (&a, &r, 8); memcpy (&b, &e, 8); printf ("%s: i %d got %.17g, FPA %.17g\n", nm[k], i, a, b); } }
	}
      printf ("%-6s %d of %d differ from FPEmulator\n", nm[k], bad, N);
    }
}

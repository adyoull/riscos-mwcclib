/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* printf's and strtod's digits, errno and flags: the same source for ordinary FPA and for MWCCLib with
   -DMWC_FPA, and the two files compared. dectest FILE COUNT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fenv.h>
#include <math.h>
static unsigned int s1 = 12345, s2 = 67890, s3 = 13579;
static unsigned int rnd (void) { s1 ^= s1 << 13; s1 ^= s1 >> 17; s1 ^= s1 << 5; s2 = s2 * 69069u + 1234567u; s3 ^= s3 << 7; s3 ^= s3 >> 9; return s1 + s2 + s3; }
typedef union { unsigned int w[2]; double d; } dw;	/* high word first */
static char b[2000];
static const char *const fm[] = { "%.20g", "%.16e", "%.17g", "%g", "%f", "%.18e", "%.15g", "%.25e", "%+.0f", "%.12f", "%G", "%.1e", "%#.19g", "%a" };
int main (int argc, char **argv)
{
  FILE *f = fopen (argv[1], "w"); int n = atoi (argv[2]), i, k, j;
  for (i = 0; i < n; i++)
    {
      dw v; unsigned int r = rnd (); v.w[0] = rnd (); v.w[1] = rnd ();
      switch (r % 8)
	{
	case 0: v.w[0] = (v.w[0] & 0x800FFFFF) | (1023 - 20 + (r >> 8) % 90) << 20; break;	/* everyday sizes */
	case 1: v.d = (double) (int) (r >> 4) / 100.0; break;
	case 2: v.d = (double) (int) (rnd () >> (r >> 8) % 32); break;
	case 3: v.w[0] &= 0x800FFFFF; v.w[0] >>= (r >> 8) % 3 * 8; break;			/* subnormal */
	case 4: v.d = 1.0; for (k = (r >> 8) % 300; k > 0; k--) v.d *= 10.0; if (r & 0x100000) v.d = 1.0 / v.d; if (r & 0x200000) v.w[1] += (r >> 24) - 128; break;
	case 5: v.d = (double) (int) (r >> 20) / (double) (1 << (r >> 8) % 12); break;	/* ties */
	}
      if (((v.w[0] >> 20) & 0x7FF) == 0x7FF && i % 50) v.w[0] ^= 0x40000000;
      if (((v.w[0] >> 20) & 0x7FF) == 0x7FF) v.w[0] |= 0x80000;
      for (k = 0; k < sizeof fm / sizeof fm[0]; k++)
	{
	  double m = v.d < 0 ? -v.d : v.d; int fl;
	  if ((fm[k][strlen (fm[k]) - 1] == 'f') && m > 1e15) continue;
	  feclearexcept (FE_ALL_EXCEPT); sprintf (b, fm[k], v.d); fl = fetestexcept (FE_ALL_EXCEPT);
	  fprintf (f, "%.8x%.8x %s %s %x\n", v.w[0], v.w[1], fm[k], b, fl);
	}
      for (k = 0; k < 6; k++)
	{
	  char *p = b, *e; int d = 1 + rnd () % (k < 3 ? 17 : 26), dot = rnd () % (d + 1), x = (int) (rnd () % (k % 2 ? 40 : 660)) - (k % 2 ? 20 : 340); double g; float h; dw o; int er, fl;
	  if (rnd () & 1) *p++ = '-';
	  if (k == 5 && i % 10 == 0) x *= 4;
	  for (j = 0; j < d; j++) { if (j == dot) *p++ = '.'; *p++ = '0' + (rnd () % 12) % 10; }
	  if (k != 1) p += sprintf (p, "e%d", x); *p = 0;
	  if (k == 2 && i % 4 == 0) strcpy (b, "0.000000000000000000000012345678901234567890"), b[20 + i % 9] = '7';
	  feclearexcept (FE_ALL_EXCEPT); errno = 0; g = strtod (b, &e); er = errno; fl = fetestexcept (FE_ALL_EXCEPT); o.d = g;
	  fprintf (f, "%s = %.8x%.8x errno %d end %d flags %x", b, o.w[0], o.w[1], er, (int) (e - b), fl);
	  errno = 0; h = -1; j = sscanf (b, "%f", &h); fl = fetestexcept (FE_ALL_EXCEPT); er = errno; o.d = h; fprintf (f, " %d %.8x%.8x %d %x\n", j, o.w[0], o.w[1], er, fl);
	}
    }
  fclose (f); return 0;
}

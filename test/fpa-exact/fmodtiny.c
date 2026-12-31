/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* fmod and remainder of a subnormal, with the answer used in different ways: fmodtiny FILE. */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <setjmp.h>
#include "kernel.h"
#include <errno.h>
static jmp_buf jb; static FILE *O; static volatile float VF; static volatile double VD; static void sg (int n) { (void) n; longjmp (jb, 1); }
#define G(nm, st) { signal (SIGFPE, sg); if (!setjmp (jb)) st; else { _kernel_oserror *e = _kernel_last_oserror (); fprintf (O, " " nm " %x", e ? e->errnum : 1); }; }
static float F (unsigned u) { float f; memcpy (&f, &u, 4); return f; }
static double D (unsigned h, unsigned l) { unsigned u[2]; double f; u[0] = h; u[1] = l; memcpy (&f, u, 8); return f; }
static unsigned B (float f) { unsigned u; memcpy (&u, &f, 4); return u; }
static void pd (const char *s, volatile double *q) { double d = *q; unsigned u[2]; memcpy (u, &d, 8); fprintf (O, " %s %08x.%08x", s, u[0], u[1]); }
static void pf (const char *s) { unsigned u; memcpy (&u, (void *) &VF, 4); fprintf (O, " %s %08x", s, u); }
static float gf; static double gd;
#define FL(n, ex) fprintf (O, n); G ("dbl", (VD = ex, pd ("dbl", &VD))) G ("mul", (VF = ex * a, pf ("mul"))) G ("rmul", (VF = a * ex, pf ("rmul"))) G ("big", (VF = ex * 1e30f, pf ("big"))) G ("add", (VF = ex + b, pf ("add"))) G ("radd", (VF = b + ex, pf ("radd"))) G ("sub", (VF = ex - b, pf ("sub"))) G ("rsub", (VF = b - ex, pf ("rsub"))) \
  G ("div", (VF = ex / c, pf ("div"))) G ("div3", (VF = ex / 3.0f, pf ("div3"))) G ("rnd", (VF = ceilf (ex), pf ("ceil"))) G ("rnd", (VF = truncf (ex), pf ("trunc"))) G ("mself", (VF = ex * ex, pf ("mself"))) G ("nmul", (VF = -ex * a, pf ("nmul"))) G ("mul0", (VF = ex * 0.0f, pf ("mul0"))) G ("rdiv", (VF = b / ex, pf ("rdiv"))) G ("neg", (VF = -ex, pf ("neg"))) G ("abs", (VF = (fabsf) (ex), pf ("abs"))) fprintf (O, "\n   "); fprintf (O, " cmp %d%d%d%d%d%d int %d", ex < s, ex > s, ex == s, s < ex, ex < 0, ex > 0, (int) (ex * 1e38f)); \
  G ("sqrt", (VF = sqrtf (ex), pf ("sqrt"))) G ("arg", (VF = floorf (ex), pf ("arg"))) G ("fmax", (VF = fmaxf (ex, -1), pf ("fmax"))) G ("dadd", (VD = ex + 1e-300, pd ("dadd", &VD))) G ("dmul", (VD = ex * da, pd ("dmul", &VD))) G ("dcast", (VD = (double) ex, pd ("dcast", &VD))) { float f = ex; G ("loc", (VF = f, pf ("loc"))) G ("locd", (VD = f, pd ("locd", &VD))) G ("loc2", (VF = f * a, pf ("loc2"))) } gf = ex; G ("glob", (VF = gf, pf ("glob"))) G ("globd", (VD = gf, pd ("globd", &VD))) fprintf (O, "\n");
#define DL(n, ex) fprintf (O, n); G ("val", (VD = ex, pd ("val", &VD))) G ("mul", (VD = ex * da, pd ("mul", &VD))) G ("rmul", (VD = da * ex, pd ("rmul", &VD))) G ("add", (VD = ex + db, pd ("add", &VD))) G ("sub", (VD = ex - db, pd ("sub", &VD))) G ("rsub", (VD = db - ex, pd ("rsub", &VD))) G ("div", (VD = ex / 0.5, pd ("div", &VD))) G ("div3", (VD = ex / 3.0, pd ("div3", &VD))) G ("rnd", (VD = ceil (ex), pd ("ceil", &VD))) G ("rnd", (VD = trunc (ex), pd ("trunc", &VD))) G ("rnd", (VD = rint (ex), pd ("rint", &VD))) G ("a", (VD = fabs (-ex), pd ("dabs", &VD))) G ("rdiv", (VD = db / ex, pd ("rdiv", &VD))) G ("neg", (VD = -ex, pd ("neg", &VD))) G ("flt", (VF = (float) ex, pf ("flt"))) \
  fprintf (O, " cmp %d%d%d%d%d", ex < ds, ex > ds, ex == ds, ex < 0, ex > 0); G ("sqrt", (VD = sqrt (ex), pd ("sqrt", &VD))) G ("floor", (VD = floor (ex), pd ("floor", &VD))) { double f = ex; G ("loc", (VD = f, pd ("loc", &VD))) G ("loc2", (VD = f * da, pd ("loc2", &VD))) } gd = ex; G ("glob", (VD = gd, pd ("glob", &VD))) fprintf (O, "\n");
int main (int argc, char **argv)
{
  static const unsigned t[] = { 1, 0x3f81, 0x400000, 0x7fffff, 0x800abcde, 0x807fffff, 0x800001 }; int i; (void) argc; O = fopen (argv[1], "w");
  volatile float va = 2.0f, vb = 1e-38f, vc = 0.25f, vs = F (0x3f80); volatile double vda = 2.0, vdb = 1e-308;
  for (i = 0; i < 7; i++)
  { volatile float x = F (t[i]), y = 1.0f; float a = va, b = vb, c = vc, s = F ((t[i] & 0x7fffffff) - 1); double da = vda;
    fprintf (O, "%08x: ", t[i]); FL ("fmodf", fmodf (x, y)); FL ("remainderf", remainderf (x, y)) s = vs; fprintf (O, " "); fprintf (O, "cmp3f80 %d%d%d\n", fmodf (x, y) < s, fmodf (x, y) > s, fmodf (x, y) == s); }
  for (i = 0; i < 6; i++)
  { static const unsigned q[][2] = { {0, 1}, {0, 0x12345678}, {0x80000, 0}, {0xfffff, 0xffffffff}, {0x800abcde, 7}, {0x100000, 1} };
    volatile double x = D (q[i][0], q[i][1]), y = 1.0; double da = vda, db = vdb, ds = D (0, 0x100);
    fprintf (O, "%08x.%08x: ", q[i][0], q[i][1]); DL ("fmod", fmod (x, y)); DL ("remainder", remainder (x, y)) }
  fclose (O); return 0;
}

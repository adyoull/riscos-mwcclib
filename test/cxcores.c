/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* Complex sums on core 0, then on every core: cxcores [N [C]], N times fewer of each; C: core 0 only */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <complex.h>
#include "mwcjobs.h"
#define ITEMS 200
#ifndef TIMES
#define TIMES 1                         /* -DTIMES=10 for the fast build, which is over too soon */
#endif
typedef struct { int what, n; double complex part[ITEMS]; } Work;
static void item (void *arg, int i)
{
  Work *w = arg; int k, n = w->n; double complex z = CMPLX (0.3, 0.4), v = CMPLX (1.0001, 0.0002), s = CMPLX (0.3 + i * 0.001, 0.4);
  switch (w->what)
  {
    case 0: for (k = 0; k < n; k++) s = s * v; break;
    case 1: for (k = 0; k < n; k++) s = s / v; break;
    case 2: for (k = 0; k < n; k++) s = csqrt (s) + z; break;
    case 3: for (k = 0; k < n; k++) s = clog (s) + 2; break;
    case 4: for (k = 0; k < n; k++) s = cexp (s) * 0.3; break;
    case 5: for (k = 0; k < n; k++) s = casin (s) * 0.5; break;
  }
  w->part[i] = s;
}
static double go (Work *w, int threads)
{
  clock_t t = clock (); mwcj_job *job = mwcj_start (item, w, ITEMS, threads); int bad = !job || mwcj_wait (job) != 0;
  if (job) mwcj_end (job);
  if (bad) { printf ("The job failed\n"); exit (1); }
  return (double) (clock () - t) / CLOCKS_PER_SEC;
}
int main (int argc, char **argv)
{
  static const char *name[] = { "multiply", "divide", "csqrt", "clog", "cexp", "casin" };
  static Work a, b; int d = argc > 1 ? atoi (argv[1]) : 1, j;
  printf ("worker cores: %d\n", mwcj_cores ());
  for (j = 0; j < 6; j++)
  {
    double one, all; int n = (j < 2 ? 10000 : 2000) * TIMES / d;
    a.what = b.what = j; a.n = b.n = n;
    one = go (&a, MWCJ_CORE0);
    printf ("%s: %d on core 0 %.2f s", name[j], n * ITEMS, one);
    if (argc < 3) { all = go (&b, 0); printf (", every core %.2f s, %s", all, memcmp (a.part, b.part, sizeof a.part) ? "DIFFERENT" : "the same bits"); }
    printf ("\n");
  }
  return 0;
}

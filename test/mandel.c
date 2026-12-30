/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* mandel: a Mandelbrot set, 640 by 480, in plain C doubles, timed on core 0
   and then on MWC's worker cores. The same source is built with CLib and FPA,
   with MWCCLib, and with MWCCLib and -DMWC_FPA. mandel [output file] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kernel.h"
#include "mwcjobs.h"

#define W 640
#define H 480
static int first[W * H], counts[W * H];

static int now (void) { _kernel_swi_regs r; _kernel_swi (0x42, &r, &r); return r.r[0]; }

static void row (void *arg, int yy)
{
  int *p = (int *) arg + yy * W, xx, n;
  double cr, ci = 1.125 - yy * 0.0046875, zr, zi, a, b;
  for (xx = 0; xx < W; xx++)
    {
      cr = -2.25 + xx * 0.0046875;
      for (zr = cr, zi = ci, n = 0; n < 200; n++)
        { a = zr * zr; b = zi * zi; if (a + b > 4.0) break; zi = 2 * zr * zi + ci; zr = a - b + cr; }
      p[xx] = n;
    }
}

int main (int argc, char **argv)
{
  FILE *o = argc > 1 ? fopen (argv[1], "w") : stdout; int i, t, left; unsigned int sum = 0; mwcj_job *j;
  if (!o) return 1;
  t = now (); for (i = 0; i < H; i++) row (first, i); t = now () - t;
  for (i = 0; i < W * H; i++) sum = sum * 31 + first[i];
  fprintf (o, "core 0: %d.%02d s, picture %08x\n", t / 100, t % 100, sum); fflush (o);
  if (!mwcj_cores ()) { fprintf (o, "no worker cores\n"); fclose (o); return 0; }
  t = now (); j = mwcj_start (row, counts, H, 0); if (!j) { fprintf (o, "no job\n"); fclose (o); return 1; }
  while ((left = mwcj_poll (j, 5)) > 0) if (now () - t > 6000) break;
  mwcj_end (j); t = now () - t;
  if (left) fprintf (o, "%d workers: the job failed (%d)\n", mwcj_cores (), left);
  else fprintf (o, "%d workers: %d.%02d s, %s\n", mwcj_cores (), t / 100, t % 100, memcmp (first, counts, sizeof first) ? "DIFFERENT" : "the same picture");
  fprintf (o, "done\n"); fclose (o); return 0;
}

/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
/* setjmp and longjmp on core 0, on a stack that isn't CLib's, and on MWC's worker cores: sjtest [items] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <math.h>
#include "mwcjobs.h"
extern int onstack (int (*f) (int), int arg, char *top, char *limit);
static int bad;
static void deep (jmp_buf e, int n, int v, double *d) { volatile char pad[64]; pad[n & 63] = (char) n; *d += sqrt (n); if (n == 0) longjmp (e, v); deep (e, n - 1, v, d); pad[0]++; }
/* bits set for what's wrong; 0 is right */
static int one (int k)
{
  jmp_buf e, e2; double a = k * 0.5, b = a * a + 1, s = 0, w = 0; float f = (float) k / 3; int i, r, x = k * 7, y = k ^ 0x55, z = ~k; volatile int n = 0, wrong = 0;
  for (i = 20; i >= 0; i--) w += sqrt (i);
  r = setjmp (e);
  if (r == 0) { if (n) wrong |= 1; n = 1; deep (e, 20, k % 5, &s); wrong |= 2; }
  if (n == 1)
    {
      if (r != (k % 5 ? k % 5 : 1)) wrong |= 4;
      if (a != k * 0.5 || b != k * 0.5 * (k * 0.5) + 1 || f != (float) k / 3) wrong |= 8;
      if (x != k * 7 || y != (k ^ 0x55) || z != ~k) wrong |= 16;
      if (s != w) wrong |= 32;
      n = 2;
      if (setjmp (e2) == 0) deep (e, 3, 9, &s);		/* one inside the other: back to the first */
      wrong |= 64;
    }
  else if (r != 9 || n != 2) wrong |= 128;
  return wrong;
}
static int *got;
static void job (void *arg, int i) { int j, w = 0; (void) arg; for (j = 0; j < 50; j++) w |= one (i * 50 + j); got[i] = w + 1000; }
static int group (int i) { int j, w = 0; for (j = 0; j < 50; j++) w |= one (i * 50 + j); return w; }
int main (int argc, char **argv)
{
  int items = argc > 1 ? atoi (argv[1]) : 200, i, w = 0; char *st = malloc (16384); mwcj_job *j;
  for (i = 0; i < 40; i++) w |= group (i);
  printf ("core 0: %s (%d)\n", w ? "WRONG" : "right", w); bad |= w;
  memset (st, 0, 16384); for (w = i = 0; i < 40; i++) w |= onstack (group, i, st + 16384, st + 1024);
  printf ("another stack: %s (%d)\n", w ? "WRONG" : "right", w); bad |= w;
  *(unsigned int *) (void *) (st + 464) = 0xF60690FF; *(int *) (void *) (st + 476) = 4096;
  for (w = i = 0; i < 40; i++) w |= onstack (group, i, st + 16384, st + 1024);
  printf ("another stack, with an old mark in it: %s (%d)\n", w ? "WRONG" : "right", w); bad |= w;
  got = calloc (items, sizeof *got);
  printf ("worker cores: %d\n", mwcj_cores ());
  if (mwcj_cores ())
    {
      j = mwcj_start (job, 0, items, 0);
      while ((i = mwcj_poll (j, 0)) > 0) ;		/* (poll, not wait: the workers do them all) */
      mwcj_end (j); for (w = 0, j = 0; w < items && got[w] == 1000; w++) ;
      printf ("on them: %s\n", i ? "THE JOB FAILED" : w < items ? "WRONG" : "right"); bad |= i || w < items;
    }
  puts (bad ? "FAILED" : "passed"); return bad != 0;
}

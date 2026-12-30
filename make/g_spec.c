/* Copyright (c) 2026 Andrew Youll. MIT licence. erf and gamma (musl's). */
#include "shim.h"
double lgamma_r (double, int *); float lgammaf_r (float, int *);
D1 (erf) D1 (erfc) D1 (tgamma) F1 (erff) F1 (erfcf) F1 (tgammaf)
D X(lgamma) (D a) { int s; return out (lgamma_r (in (a), &s)); }
F X(lgammaf) (D a) { int s; return fout (lgammaf_r (nin (a), &s)); }

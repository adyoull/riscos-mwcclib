/* Copyright (c) 2026 Andrew Youll. MIT licence. VFP's own square root, for musl's functions too. */
double sqrt (double x) { __asm__ ("vsqrt.f64 %P0, %P1" : "=w" (x) : "w" (x)); return x; }
float sqrtf (float x) { __asm__ ("vsqrt.f32 %0, %1" : "=t" (x) : "t" (x)); return x; }

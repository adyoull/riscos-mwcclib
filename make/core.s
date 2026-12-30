@ Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
@ What the DDE's compiler calls for sums with -apcs /softfp, in VFP. A double is
@ r0 (high word), r1 (low word); the second one r2, r3.
	.arch	armv7-a
	.fpu	vfpv3-d16
	.arm
	.macro	fn n
	.section .text.X_\n,"ax",%progbits
	.global	X_\n
	.type	X_\n,%function
	.balign	8
X_\n:
	.endm
	.macro	dop n, op, x, y
	fn	\n
	vmov	d0, r1, r0
	vmov	d1, r3, r2
	\op\().f64 d0, \x, \y
	vmov	r1, r0, d0
	mov	pc, lr
	.endm
	.macro	fop n, op, x, y
	fn	\n
	vmov	s0, r0
	vmov	s1, r1
	\op\().f32 s0, \x, \y
	vmov	r0, s0
	mov	pc, lr
	.endm
	dop	_dadd, vadd, d0, d1
	dop	_dsub, vsub, d0, d1
	dop	_drsb, vsub, d1, d0
	dop	_dmul, vmul, d0, d1
	dop	_ddiv, vdiv, d0, d1
	dop	_drdiv, vdiv, d1, d0
	fop	_fadd, vadd, s0, s1
	fop	_fsub, vsub, s0, s1
	fop	_frsb, vsub, s1, s0
	fop	_fmul, vmul, s0, s1
	fop	_fdiv, vdiv, s0, s1
	fop	_frdiv, vdiv, s1, s0
	fn	_dneg
	eor	r0, r0, #0x80000000
	mov	pc, lr
	fn	_fneg
	eor	r0, r0, #0x80000000
	mov	pc, lr
@ 1 or 0; with a NaN only "not equal" is true
	.macro	cmps n, cc
	fn	_d\n
	vmov	d0, r1, r0
	vmov	d1, r3, r2
	mov	r0, #0
	vcmp.f64 d0, d1
	vmrs	APSR_nzcv, fpscr
	mov\cc	r0, #1
	mov	pc, lr
	fn	_f\n
	vmov	s0, r0
	vmov	s1, r1
	mov	r0, #0
	vcmp.f32 s0, s1
	vmrs	APSR_nzcv, fpscr
	mov\cc	r0, #1
	mov	pc, lr
	.endm
	cmps	eq, eq
	cmps	neq, ne
	cmps	gr, gt
	cmps	geq, ge
	cmps	ls, mi
	cmps	leq, ls
	.macro	todbl n, ty
	fn	\n
	vmov	s0, r0
	vcvt.f64.\ty d0, s0
	vmov	r1, r0, d0
	mov	pc, lr
	.endm
	todbl	_dflt, s32
	todbl	_dfltu, u32
	todbl	_f2d, f32
	.macro	tosgl n, ty
	fn	\n
	vmov	s0, r0
	vcvt.f32.\ty s0, s0
	vmov	r0, s0
	mov	pc, lr
	.endm
	tosgl	_fflt, s32
	tosgl	_ffltu, u32
	fn	_d2f
	vmov	d0, r1, r0
	vcvt.f32.f64 s0, d0
	vmov	r0, s0
	mov	pc, lr
	fn	_dfix
	vmov	d0, r1, r0
	vcvt.s32.f64 s0, d0
	vmov	r0, s0
	mov	pc, lr
	fn	_ffix
	vmov	s0, r0
	vcvt.s32.f32 s0, s0
	vmov	r0, s0
	mov	pc, lr
@ (a negative one goes through int, as the DDE's own FPA code does)
	fn	_dfixu
	vmov	d0, r1, r0
	cmp	r0, #0
	vcvtpl.u32.f64 s0, d0
	vcvtmi.s32.f64 s0, d0
	vmov	r0, s0
	mov	pc, lr
	fn	_ffixu
	vmov	s0, r0
	cmp	r0, #0
	vcvtpl.u32.f32 s0, s0
	vcvtmi.s32.f32 s0, s0
	vmov	r0, s0
	mov	pc, lr

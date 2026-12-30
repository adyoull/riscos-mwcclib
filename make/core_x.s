@ Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
@ What the DDE's compiler calls for sums (MWC_FPA: with FPA's errors) with -apcs /softfp, in VFP. A double is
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
@ an infinite answer, or not a number: g_fpa.c sees whether it's an error. a, b: the operands in order
	.macro	dop n, op, x, y, a=0, b=1, div=0
	fn	\n
	vmov	d0, r1, r0
	vmov	d1, r3, r2
	\op\().f64 d2, \x, \y
	vmov	r1, r0, d2
	mov	ip, r0, lsl #1
	.if	\div
	sub	ip, ip, #0x240000		@ up to a little over 2^-1022 as well
	cmn	ip, #0x440000
	.else
	cmn	ip, #0x200000
	.endif
	movcc	pc, lr
	mov	ip, #\div
	vmov	r3, r2, d\a
	vmov.f64 d0, d\b
	b	slowd
	.endm
	.section .text.slow,"ax",%progbits
	.type	slowd,%function
slowd:	push	{r4, lr}
	sub	sp, sp, #16
	str	ip, [sp, #8]
	vmov	ip, lr, d0
	str	lr, [sp]
	str	ip, [sp, #4]
	bl	imp___mwc_slowd
	add	sp, sp, #16
	pop	{r4, pc}
	.type	slowf,%function
slowf:	push	{r4, lr}
	bl	imp___mwc_slowf
	pop	{r4, pc}
	.type	slowc,%function
slowc:	push	{r4, lr}
	sub	sp, sp, #8
	str	ip, [sp, #4]
	mov	ip, #0
	ldr	lr, [sp, #4]
	and	ip, lr, #1
	mov	lr, lr, lsr #1
	str	ip, [sp]
	str	lr, [sp, #4]
	bl	imp___mwc_slowc
	add	sp, sp, #8
	pop	{r4, pc}
	.macro	fop n, op, x, y, a=0, b=1, div=0
	fn	\n
	vmov	s0, r0
	vmov	s1, r1
	\op\().f32 s2, \x, \y
	vmov	r0, s2
	mov	ip, r0, lsl #1
	.if	\div
	sub	ip, ip, #0x1200000
	cmn	ip, #0x2200000
	.else
	cmn	ip, #0x1000000
	.endif
	movcc	pc, lr
	vmov	r1, s\a
	vmov	r2, s\b
	mov	r3, #\div
	b	slowf
	.endm
	dop	_dadd, vadd, d0, d1
	dop	_dsub, vsub, d0, d1
	dop	_drsb, vsub, d1, d0
	dop	_dmul, vmul, d0, d1, 0, 1, 2
	dop	_ddiv, vdiv, d0, d1, 0, 1, 1
	dop	_drdiv, vdiv, d1, d0, 1, 0, 1
	fop	_fadd, vadd, s0, s1
	fop	_fsub, vsub, s0, s1
	fop	_frsb, vsub, s1, s0
	fop	_fmul, vmul, s0, s1, 0, 1, 2
	fop	_fdiv, vdiv, s0, s1, 0, 1, 1
	fop	_frdiv, vdiv, s1, s0, 1, 0, 1
	fn	_dneg
	eor	r0, r0, #0x80000000
	mov	pc, lr
	fn	_fneg
	eor	r0, r0, #0x80000000
	mov	pc, lr
@ 1 or 0; with a NaN only "not equal" is true
	.macro	cmps n, cc, quiet=2
	fn	_d\n
	vmov	d0, r1, r0
	vmov	d1, r3, r2
	vcmp.f64 d0, d1
	mov	ip, #0
	vmrs	APSR_nzcv, fpscr
	mov\cc	ip, #1
	movvc	r0, ip
	movvc	pc, lr
	orr	ip, ip, #\quiet
	b	slowc
	fn	_f\n
	vmov	s0, r0
	vmov	s1, r1
	vcmp.f32 s0, s1
	mov	r2, #0
	vmrs	APSR_nzcv, fpscr
	mov\cc	r2, #1
	movvc	r0, r2
	movvc	pc, lr
	mov	r3, #\quiet
	b	imp___mwc_slowcf
	.endm
	cmps	eq, eq, 0
	cmps	neq, ne, 0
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
	vcvt.f32.f64 s4, d0
	vmov	r2, s4
	mov	ip, r2, lsl #1
	sub	ip, ip, #0x1200000
	cmn	ip, #0x2200000
	movcc	r0, r2
	movcc	pc, lr
	orrs	ip, r1, r0, lsl #1		@ 0
	moveq	r0, r2
	moveq	pc, lr
	push	{r4, lr}
	sub	sp, sp, #16
	mov	r4, r2
	mov	r3, r1
	mov	r2, r0
	mov	ip, #0
	str	ip, [sp]
	str	ip, [sp, #4]
	mov	ip, #3
	str	ip, [sp, #8]
	bl	imp___mwc_slowd
	mov	r0, r4
	add	sp, sp, #16
	pop	{r4, pc}
	fn	_dfix
	vmov	d0, r1, r0
	ubfx	ip, r0, #20, #11
	vcvt.s32.f64 s0, d0
	movw	r2, #1023 + 31		@ 2^31 or more
	cmp	ip, r2
	vmovcc	r0, s0
	movcc	pc, lr
	vmov	r2, s0
	mov	r3, #0
	b	imp___mwc_slowi
	fn	_ffix
	vmov	s0, r0
	mov	ip, r0, lsl #1
	vcvt.s32.f32 s0, s0
	cmp	ip, #0x9E000000
	vmovcc	r0, s0
	movcc	pc, lr
	vmov	r1, s0
	mov	r2, #0
	b	imp___mwc_slowif
@ (a negative one goes through int, as the DDE's own FPA code does)
	fn	_dfixu
	vmov	d0, r1, r0
	vldr	d1, two31
	cmp	r0, #0
	vsub.f64 d2, d0, d1		@ rounded there: 255.99999999999994 gives 256
	vadd.f64 d2, d2, d1
	vcvt.u32.f64 s0, d2
	ubfx	ip, r0, #20, #11
	movw	r2, #1023 + 32		@ 2^32 or more
	cmppl	ip, r2
	vmovcc	r2, s0
	movcc	r0, r2
	movcc	pc, lr
	vmov	r2, s0
	mov	r3, #1
	b	imp___mwc_slowi
	.balign	8
two31:	.word	0, 0x41E00000
	fn	_ffixu
	vmov	s0, r0
	vldr	d1, ftwo31
	cmp	r0, #0
	vcvt.f64.f32 d0, s0
	vsub.f64 d2, d0, d1
	vadd.f64 d2, d2, d1
	vcvt.u32.f64 s0, d2
	mov	ip, r0, lsl #1
	cmppl	ip, #0x9F000000
	vmovcc	r1, s0
	movcc	r0, r1
	movcc	pc, lr
	vmov	r1, s0
	mov	r2, #1
	b	imp___mwc_slowif
	.balign	8
ftwo31:	.word	0, 0x41E00000
@ CLib's square root: only for an ordinary number above 0
	fn	sqrt
	mov	ip, r0, lsl #1
	cmp	r0, #0x100000
	blt	imp___mwc_xsqrt
	cmn	ip, #0x200000
	bcs	imp___mwc_xsqrt
	vmov	d0, r1, r0
	vsqrt.f64 d0, d0
	vmov	r1, r0, d0
	mov	pc, lr
	fn	__mwc_fpnote		@ add to VFP's own flags. Underflow is in bit 7, which VFP itself only
	and	r2, r0, #8		@ sets if small numbers are taken as 0: bit 3 is by its rule, not FPA's
	bic	r0, r0, #8
	orr	r0, r0, r2, lsl #4
	and	r2, r1, #8
	orr	r1, r1, r2, lsl #4
	vmrs	r2, fpscr
	bic	r3, r2, r1
	orr	r3, r3, r0
	cmp	r3, r2
	vmsrne	fpscr, r3
	ubfx	r0, r2, #27, #1
	mov	pc, lr

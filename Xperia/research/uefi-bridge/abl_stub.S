/*
 * ABL UEFI-stage probe stub for lilac (MSM8998/A540).
 *
 * Injected into LinuxLoader-p114 code cave 0xE6C28 (RAM via xperable, no UFS
 * write). Hook: 0x281FC (fastboot dispatcher entry) is patched from
 *   str x28, [sp, #-64]!     (0xf81c0ffc)
 * to
 *   b   0xe6c28              (0x1402f90b)
 * The stub saves every general register, probes the TZ secure-SMMU SCM
 * entry points from the ABL (UEFI) EL context, stores the results in IMEM
 * (0x146bf800), restores all state, then executes the original instruction
 * and resumes at 0x28200.
 *
 * IMEM layout (survives the ABL -> shim handoff):
 *   [0] 0x41424c31 'ALB1' magic
 *   [1] restore_sec_cfg(18,5) status
 *   [2] restore_sec_cfg(18,5) value
 *   [3] set_cb_format(18,5,1) status
 *   [4] set_cb_format(18,5,1) value
 *
 * Linked at 0xE6C28 so the final "b 0x28200" is a correct RVA branch.
 */
	.section .text
	.globl _start
_start:
	sub	sp, sp, #0x200
	stp	x0, x1, [sp, #0x00]
	stp	x2, x3, [sp, #0x10]
	stp	x4, x5, [sp, #0x20]
	stp	x6, x7, [sp, #0x30]
	stp	x8, x9, [sp, #0x40]
	stp	x10, x11, [sp, #0x50]
	stp	x12, x13, [sp, #0x60]
	stp	x14, x15, [sp, #0x70]
	stp	x16, x17, [sp, #0x80]
	stp	x18, x19, [sp, #0x90]
	stp	x20, x21, [sp, #0xa0]
	stp	x22, x23, [sp, #0xb0]
	stp	x24, x25, [sp, #0xc0]
	stp	x26, x27, [sp, #0xd0]
	stp	x28, x29, [sp, #0xe0]
	str	x30, [sp, #0xf0]
	mrs	x9, nzcv
	str	x9, [sp, #0xf8]

	/* IMEM base (x19) and DDR scratch (x20); both callee-saved across SMC
	 * per SMCCC. The DDR copy is readable via xperable without booting. */
	movz	x19, #0xf800
	movk	x19, #0x146b, lsl #16
	movz	x20, #0xf000
	movk	x20, #0x9d7f, lsl #16
	movz	x21, #0x4c31
	movk	x21, #0x4142, lsl #16		/* 'ALB1' */
	str	x21, [x19, #0]
	str	x21, [x20, #0]

	/* restore_sec_cfg(sec_id=18, cb=5): SVC_MP 0xC cmd 2, arginfo 2 */
	movz	x0, #0x0c02
	movk	x0, #0x4200, lsl #16		/* 0x42000c02 */
	mov	x1, #2
	mov	x2, #18
	mov	x3, #5
	mov	x4, #0
	mov	x5, #0
	mov	x6, #0
	mov	x7, #0
	mov	w22, #0
1:	smc	#0
	cmp	x0, #1				/* interrupted: resend fn=1 */
	b.ne	2f
	mov	x0, #1
	add	w22, w22, #1
	cmp	w22, #20
	b.lo	1b
2:	str	x0, [x19, #8]
	str	x1, [x19, #16]
	str	x0, [x20, #8]
	str	x1, [x20, #16]

	/* set_cb_format(18,5,1): SVC_SMMU_PROGRAM 0x15 cmd 1, arginfo 3 */
	movz	x0, #0x1501
	movk	x0, #0x4200, lsl #16		/* 0x42001501 */
	mov	x1, #3
	mov	x2, #18
	mov	x3, #5
	mov	x4, #1
	mov	x5, #0
	mov	x6, #0
	mov	x7, #0
	mov	w22, #0
3:	smc	#0
	cmp	x0, #1
	b.ne	4f
	mov	x0, #1
	add	w22, w22, #1
	cmp	w22, #20
	b.lo	3b
4:	str	x0, [x19, #24]
	str	x1, [x19, #32]
	str	x0, [x20, #24]
	str	x1, [x20, #32]

	/* restore everything, then run the replaced instruction */
	ldr	x9, [sp, #0xf8]
	msr	nzcv, x9
	ldr	x30, [sp, #0xf0]
	ldp	x28, x29, [sp, #0xe0]
	ldp	x26, x27, [sp, #0xd0]
	ldp	x24, x25, [sp, #0xc0]
	ldp	x22, x23, [sp, #0xb0]
	ldp	x20, x21, [sp, #0xa0]
	ldp	x18, x19, [sp, #0x90]
	ldp	x16, x17, [sp, #0x80]
	ldp	x14, x15, [sp, #0x70]
	ldp	x12, x13, [sp, #0x60]
	ldp	x10, x11, [sp, #0x50]
	ldp	x8, x9, [sp, #0x40]
	ldp	x6, x7, [sp, #0x30]
	ldp	x4, x5, [sp, #0x20]
	ldp	x2, x3, [sp, #0x10]
	ldp	x0, x1, [sp, #0x00]
	add	sp, sp, #0x200

	str	x28, [sp, #-64]!		/* original 0x281FC */
	.word	0x14000000		/* b . placeholder; build.sh patches to 0x28200 */

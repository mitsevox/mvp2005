/* SN ProDG's helpers for code that another compiler made: Nintendo's libraries are built with CodeWarrior,
 * which calls functions of its own runtime library for these. Assembly in SN's library, the
 * same code as in emoose/re4 @ feb6805b (src/lib/tealeaf.c), with the names of CodeWarrior's functions. */

.include "macros.inc"

.text
.balign 4

/* Turns a double into an unsigned number. */
.fn __cvt_fp2unsigned, global
	stwu r1, -0x10(r1)
	lis r9, TwoToThe31@ha
	addi r9, r9, TwoToThe31@l
	lfd f0, 0x0(r9)
	fcmpu cr0, f1, f0
	cror un, eq, gt
	bso .L__cvt_fp2unsigned_1
	fctiwz f0, f1
	stfd f0, 0x8(r1)
	lwz r3, 0xc(r1)
	b .L__cvt_fp2unsigned_2
.L__cvt_fp2unsigned_1:
	/* 2^31 and more: convert the rest and put the top bit back. */
	fsub f0, f1, f0
	fctiwz f13, f0
	stfd f13, 0x8(r1)
	lwz r3, 0xc(r1)
	xoris r3, r3, 0x8000
.L__cvt_fp2unsigned_2:
	addi r1, r1, 0x10
	blr
.endfn __cvt_fp2unsigned

/* 64-bit arithmetic, under the names that CodeWarrior's compiler calls. libgcc has the code. */
.fn __shr2u, global
	b __lshrdi3
.endfn __shr2u

.fn __div2i, global
	b __divdi3
.endfn __div2i

.fn __shl2i, global
	b __ashldi3
.endfn __shl2i

.fn __mod2i, global
	b __moddi3
.endfn __mod2i

.fn __shr2i, global
	b __ashrdi3
.endfn __shr2i

.fn __div2u, global
	b __udivdi3
.endfn __div2u

.fn __mod2u, global
	b __umoddi3
.endfn __mod2u

/* Returns where the next argument of a function with a variable number of them is. r3 is the list, r4 the
 * kind: 0 a structure, 1 a word, 2 a 64-bit number, 3 a double, 4 a vector. */
.fn __va_arg, global
	/* r5 is the number of registers, r8 the size on the stack, r9 how many registers the argument takes. */
	clrlwi r0, r4, 24
	lbz r6, 0x0(r3)
	cmplwi r0, 0x4
	addi r7, r3, 0x0
	extsb r6, r6
	li r5, 0x8
	li r8, 0x4
	li r9, 0x1
	li r10, 0x0
	li r11, 0x0
	li r12, 0x4
	bne .L__va_arg_1
	/* A vector is always on the stack, at a multiple of 16. */
	lwz r4, 0x4(r3)
	addi r0, r4, 0xf
	clrrwi r4, r0, 4
	addi r0, r4, 0x10
	stw r0, 0x4(r3)
	mr r3, r4
	blr
.L__va_arg_1:
	/* Doubles have registers of their own. */
	cmplwi r0, 0x3
	bne .L__va_arg_2
	lbz r6, 0x1(r3)
	addi r7, r3, 0x1
	li r8, 0x8
	extsb r6, r6
	li r11, 0x20
	li r12, 0x8
.L__va_arg_2:
	/* A 64-bit number starts at an odd register. */
	clrlwi r0, r4, 24
	cmplwi r0, 0x2
	bne .L__va_arg_4
	clrlwi. r0, r6, 31
	li r8, 0x8
	li r5, 0x7
	beq .L__va_arg_3
	li r10, 0x1
.L__va_arg_3:
	li r9, 0x2
.L__va_arg_4:
	/* In a register? */
	cmpw r6, r5
	bge .L__va_arg_5
	add r6, r6, r10
	lwz r5, 0x8(r3)
	mullw r3, r6, r12
	add r0, r6, r9
	add r6, r11, r3
	stb r0, 0x0(r7)
	add r6, r5, r6
	b .L__va_arg_6
.L__va_arg_5:
	/* On the stack. */
	li r0, 0x8
	stb r0, 0x0(r7)
	subi r0, r8, 0x1
	nor r6, r0, r0
	lwz r0, 0x4(r3)
	add r5, r8, r0
	subi r0, r5, 0x1
	and r6, r6, r0
	add r0, r6, r8
	stw r0, 0x4(r3)
.L__va_arg_6:
	/* For a structure the argument is its address. */
	clrlwi. r0, r4, 24
	bne .L__va_arg_7
	lwz r6, 0x0(r6)
.L__va_arg_7:
	mr r3, r6
	blr
.endfn __va_arg

.section .rodata
.balign 8
.obj TwoToThe31, global
	.double 2147483648.0
.endobj TwoToThe31

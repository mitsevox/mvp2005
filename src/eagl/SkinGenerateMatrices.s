/* libeaglSNz.a(SkinGenerateMatrices.o) in the FIFA 2005 and UEFA CL 04-05 maps.
 *
 * Bends a character's mesh to its skeleton. Up to three bones pull on each group of vertices.
 * SkinGenerateMatrices blends the matrices of a group's bones by weight, takes the result into
 * camera space and writes it to the graphics chip as the group's position matrix.
 * SkinGeneratePosMatrices and SkinGeneratePosNormalAndNormTexMapMatrices call it once for each
 * group. It is hand-written assembly with its own register rules, so only those callers can use it.
 *
 * In:   r3   the group's three weights, as floats. The lowest byte of each is its bone's number.
 *       r5   the bones' matrices, 64 bytes each
 *       r6   the matrix from the model to the camera
 *       r10  the group's number
 *       r14  gSkinConstants
 * Out:  r4   the graphics chip's write pipe
 *       r11  9 * the group's number, where its normal matrix goes
 *       f14, f15   the first row of the finished matrix, two values in each
 *       f20, f21   the second row
 *       f22, f23   the third row
 * Uses: r7 to r9, r12, f0 to f13, f16 to f19, f24, f29 to f31, cr1 */

.include "macros.inc"

.data
.balign 8

.obj gSkinConstants, global
	.4byte 0xCC008000 /* the graphics chip's write pipe */
	.4byte 0x10000B00 /* loads 12 values, a position matrix; the address is the next byte */
	.4byte 0x10000804 /* loads 9 values, a normal matrix */
	.4byte 0x10000700 /* loads 8 values; nothing uses it, nor the numbers below */
	.float 0.5
	.float -0.5
	.float -0.3
.endobj gSkinConstants

.text
.balign 4

.fn SkinGenerateMatrices, global
	/* A second weight of 0 means that one bone moves the whole group. */
	fsub f0, f0, f0
	lfs f31, 0x0(r3)
	lfs f30, 0x4(r3)
	lfs f29, 0x8(r3)
	fcmpu cr1, f30, f0
	lwz r11, 0x0(r3)
	beq cr1, .Lone_bone

	/* Three bones: find their matrices. */
	lwz r12, 0x4(r3)
	lwz r4, 0x8(r3)
	clrlslwi r11, r11, 24, 6
	clrlslwi r12, r12, 24, 6
	clrlslwi r4, r4, 24, 6
	add r7, r5, r11
	add r8, r5, r12
	add r9, r5, r4

	/* Blend them by weight into f0 to f7, two registers for each row. The products with the camera
	 * matrix start as soon as a row is blended: f14, f15 gather the first finished row and f20,
	 * f21 the second. */
	psq_l f8, 0x0(r7), 0, qr0
	psq_l f9, 0x8(r7), 0, qr0
	lfs f10, 0x0(r6)
	ps_muls0 f0, f8, f31
	psq_l f22, 0x0(r8), 0, qr0
	psq_l f23, 0x8(r8), 0, qr0
	ps_muls0 f1, f9, f31
	ps_madds0 f0, f22, f30, f0
	lfs f11, 0x10(r6)
	psq_l f22, 0x0(r9), 0, qr0
	psq_l f24, 0x8(r9), 0, qr0
	ps_madds0 f1, f23, f30, f1
	ps_madds0 f0, f22, f29, f0
	lfs f12, 0x20(r6)
	ps_madds0 f1, f24, f29, f1
	psq_l f8, 0x10(r7), 0, qr0
	ps_muls0 f14, f0, f10
	psq_l f9, 0x18(r7), 0, qr0
	ps_muls0 f2, f8, f31
	lfs f13, 0x30(r6)
	ps_muls0 f3, f9, f31
	lfs f16, 0x4(r6)
	ps_muls0 f15, f1, f10
	psq_l f22, 0x10(r8), 0, qr0
	ps_muls0 f20, f0, f16
	psq_l f23, 0x18(r8), 0, qr0
	ps_muls0 f21, f1, f16
	lfs f17, 0x14(r6)
	ps_madds0 f2, f22, f30, f2
	lfs f18, 0x24(r6)
	ps_madds0 f3, f23, f30, f3
	psq_l f22, 0x10(r9), 0, qr0
	psq_l f24, 0x18(r9), 0, qr0
	ps_madds0 f2, f22, f29, f2
	lfs f19, 0x34(r6)
	ps_madds0 f3, f24, f29, f3
	psq_l f8, 0x20(r7), 0, qr0
	ps_madds0 f14, f2, f11, f14
	psq_l f9, 0x28(r7), 0, qr0
	ps_muls0 f4, f8, f31
	ps_madds0 f20, f2, f17, f20
	ps_muls0 f5, f9, f31
	psq_l f22, 0x20(r8), 0, qr0
	ps_madds0 f15, f3, f11, f15
	psq_l f23, 0x28(r8), 0, qr0
	ps_madds0 f21, f3, f17, f21
	ps_madds0 f4, f22, f30, f4
	ps_madds0 f5, f23, f30, f5
	psq_l f22, 0x20(r9), 0, qr0
	psq_l f24, 0x28(r9), 0, qr0
	ps_madds0 f4, f22, f29, f4
	ps_madds0 f5, f24, f29, f5
	psq_l f8, 0x30(r7), 0, qr0
	ps_madds0 f14, f4, f12, f14
	psq_l f9, 0x38(r7), 0, qr0
	ps_muls0 f6, f8, f31
	ps_madds0 f15, f5, f12, f15
	ps_muls0 f7, f9, f31
	psq_l f22, 0x30(r8), 0, qr0
	ps_madds0 f20, f4, f18, f20
	psq_l f23, 0x38(r8), 0, qr0
	ps_madds0 f6, f22, f30, f6
	ps_madds0 f21, f5, f18, f21
	ps_madds0 f7, f23, f30, f7
	psq_l f22, 0x30(r9), 0, qr0
	psq_l f24, 0x38(r9), 0, qr0
	ps_madds0 f6, f22, f29, f6
	ps_madds0 f7, f24, f29, f7

	/* Send the command, with the matrix's address (12 values for each group) in its last byte,
	 * and the rows as they finish. */
	lwz r12, 0x4(r14)
	lwz r4, 0x0(r14)
	lfs f10, 0x8(r6)
	ps_madds0 f14, f6, f13, f14
	mulli r11, r10, 0xc
	lfs f11, 0x18(r6)
	ps_madds0 f20, f6, f19, f20
	lfs f12, 0x28(r6)
	ps_madds0 f15, f7, f13, f15
	ps_madds0 f21, f7, f19, f21
	stw r12, 0x0(r4)
	stb r11, 0x0(r4)
	psq_st f14, 0x0(r4), 0, qr0
	ps_muls0 f22, f0, f10
	ps_muls0 f23, f1, f10
	psq_st f15, 0x0(r4), 0, qr0
	lfs f13, 0x38(r6)
	ps_madds0 f22, f2, f11, f22
	ps_madds0 f23, f3, f11, f23
	psq_st f20, 0x0(r4), 0, qr0
	ps_madds0 f22, f4, f12, f22
	ps_madds0 f23, f5, f12, f23
	mulli r11, r10, 0x9
	ps_madds0 f22, f6, f13, f22
	ps_madds0 f23, f7, f13, f23
	psq_st f21, 0x0(r4), 0, qr0
	psq_st f22, 0x0(r4), 0, qr0
	psq_st f23, 0x0(r4), 0, qr0
	blr

.Lone_bone:
	/* One bone: use its matrix as it is, and do the rest as above. */
	clrlslwi r11, r11, 24, 6
	add r7, r5, r11
	psq_l f0, 0x0(r7), 0, qr0
	psq_l f1, 0x8(r7), 0, qr0
	lfs f10, 0x0(r6)
	lfs f11, 0x10(r6)
	lfs f12, 0x20(r6)
	psq_l f2, 0x10(r7), 0, qr0
	ps_muls0 f14, f0, f10
	ps_muls0 f15, f1, f10
	psq_l f3, 0x18(r7), 0, qr0
	lfs f13, 0x30(r6)
	lfs f16, 0x4(r6)
	ps_muls0 f20, f0, f16
	ps_muls0 f21, f1, f16
	lfs f17, 0x14(r6)
	lfs f18, 0x24(r6)
	lfs f19, 0x34(r6)
	ps_madds0 f14, f2, f11, f14
	psq_l f4, 0x20(r7), 0, qr0
	psq_l f5, 0x28(r7), 0, qr0
	ps_madds0 f15, f3, f11, f15
	ps_madds0 f20, f2, f17, f20
	ps_madds0 f21, f3, f17, f21
	psq_l f6, 0x30(r7), 0, qr0
	ps_madds0 f14, f4, f12, f14
	psq_l f7, 0x38(r7), 0, qr0
	ps_madds0 f15, f5, f12, f15
	ps_madds0 f20, f4, f18, f20
	ps_madds0 f21, f5, f18, f21

	/* Send the command, with the matrix's address (12 values for each group) in its last byte,
	 * and the rows as they finish. */
	lwz r12, 0x4(r14)
	lwz r4, 0x0(r14)
	lfs f10, 0x8(r6)
	ps_madds0 f14, f6, f13, f14
	mulli r11, r10, 0xc
	lfs f11, 0x18(r6)
	ps_madds0 f20, f6, f19, f20
	lfs f12, 0x28(r6)
	ps_madds0 f15, f7, f13, f15
	ps_madds0 f21, f7, f19, f21
	stw r12, 0x0(r4)
	stb r11, 0x0(r4)
	psq_st f14, 0x0(r4), 0, qr0
	ps_muls0 f22, f0, f10
	ps_muls0 f23, f1, f10
	psq_st f15, 0x0(r4), 0, qr0
	lfs f13, 0x38(r6)
	ps_madds0 f22, f2, f11, f22
	ps_madds0 f23, f3, f11, f23
	psq_st f20, 0x0(r4), 0, qr0
	ps_madds0 f22, f4, f12, f22
	ps_madds0 f23, f5, f12, f23
	mulli r11, r10, 0x9
	ps_madds0 f22, f6, f13, f22
	ps_madds0 f23, f7, f13, f23
	psq_st f21, 0x0(r4), 0, qr0
	psq_st f22, 0x0(r4), 0, qr0
	psq_st f23, 0x0(r4), 0, qr0
	blr
.endfn SkinGenerateMatrices

/* A function that skinned render methods for meshes without lighting call before they draw. A
 * character's vertices come in groups that share up to three bones. The function goes through the
 * groups and loads one matrix for each into the graphics chip, and each vertex then names the matrix
 * it uses. SkinGenerateMatrices (its own file) does the blending.
 *
 * void SkinGeneratePosMatrices(const COORD4* weights, int numweights,
 *                              const MATRIX4* matrixpalette, const MATRIX4* worldmatrix);
 * Hand-written assembly. */

.include "macros.inc"

.text
.balign 4

/* Position matrices only, for meshes without lighting. */
.fn SkinGeneratePosMatrices, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x7c(r1)
	/* Save the registers that SkinGenerateMatrices uses. */
	stfd f14, 0x8(r1)
	stfd f15, 0x10(r1)
	stfd f16, 0x18(r1)
	stfd f17, 0x20(r1)
	stfd f18, 0x28(r1)
	stfd f19, 0x30(r1)
	stfd f20, 0x38(r1)
	stfd f21, 0x40(r1)
	stfd f22, 0x48(r1)
	stfd f23, 0x50(r1)
	stfd f24, 0x58(r1)
	stfd f31, 0x60(r1)
	stfd f30, 0x68(r1)
	stfd f29, 0x70(r1)
	stw r14, 0x78(r1)

	/* r10 counts the groups. */
	lis r14, gSkinConstants@ha
	addi r14, r14, gSkinConstants@l
	li r10, 0x0
	mtctr r4
.Lnext_pos:
	bl SkinGenerateMatrices
	addi r3, r3, 0x10
	addi r10, r10, 0x1
	bdnz .Lnext_pos

	lwz r0, 0x80(r1)
	mtlr r0
	lfd f14, 0x8(r1)
	lfd f15, 0x10(r1)
	lfd f16, 0x18(r1)
	lfd f17, 0x20(r1)
	lfd f18, 0x28(r1)
	lfd f19, 0x30(r1)
	lfd f20, 0x38(r1)
	lfd f21, 0x40(r1)
	lfd f22, 0x48(r1)
	lfd f23, 0x50(r1)
	lfd f24, 0x58(r1)
	lfd f31, 0x60(r1)
	lfd f30, 0x68(r1)
	lfd f29, 0x70(r1)
	lwz r14, 0x78(r1)
	addi r1, r1, 0x7c
	blr
.endfn SkinGeneratePosMatrices

/* SN ProDG's start-up code: the console starts the game here. Hand-written assembly in SN's library, the
 * same code as in emoose/re4 @ feb6805b (src/lib/__start.c) but for the version number. The file's name is
 * ours, after the usual name of start-up code. */

.include "macros.inc"

/* The two sections of zeros, where the linker script puts them. */
.set BSS_START, 0x80686860
.set BSS_END, 0x806ee9b0
.set SBSS_START, 0x806ef380
.set SBSS_END, 0x806efc40

.section .init, "ax"
.balign 4

/* The game starts here. Sets the stack and the two small-data bases, readies the processor and clears the
 * memory that must start at zero. If the console was started by the debugger, the stub is set up as well
 * and the game waits for the debugger at the end; then main runs. */
.fn __start, global
	lis r1, _stack_addr@h
	ori r1, r1, _stack_addr@l
	lis r2, _SDA2_BASE_@h
	ori r2, r2, _SDA2_BASE_@l
	lis r13, _SDA_BASE_@h
	ori r13, r13, _SDA_BASE_@l
	bl ClearQuantizers
	bl ClearFloatRegisters
	bl __init_hardware
	li r0, -0x1
	stwu r1, -0x8(r1)
	stw r0, 0x4(r1)
	stw r0, 0x0(r1)
	/* Clear .bss and .sbss. */
	lis r3, BSS_START@h
	ori r3, r3, BSS_START@l
	li r4, 0x0
	lis r5, BSS_END@h
	ori r5, r5, BSS_END@l
	subf r5, r3, r5
	bl memset
	lis r3, SBSS_START@h
	ori r3, r3, SBSS_START@l
	li r4, 0x0
	lis r5, SBSS_END@h
	ori r5, r5, SBSS_END@l
	subf r5, r3, r5
	bl memset
	/* No exception belongs to the debugger yet. */
	li r4, 0x0
	lis r5, 0x8000
	stw r4, 0x44(r5)
	li r29, 0x0
	/* Did the debugger start the console? */
	lis r6, 0x8000
	ori r6, r6, 0xf4
	lwz r6, 0x0(r6)
	cmpwi r6, 0x0
	beq .L__start_1
	lwz r3, 0xc(r6)
	cmplwi r3, 0x2
	blt .L__start_1
	bl SNDebugInit
	li r29, 0x1
.L__start_1:
	bl ReadArguments
	mr r30, r3
	mr r31, r4
	bl DBInit
	bl OSInit
	/* Whether to look at the buttons depends on the kind of disc drive. */
	lis r4, 0x8000
	lhz r3, 0x30e6(r4)
	andi. r4, r3, 0x8000
	beq .L__start_2
	andi. r3, r3, 0x7fff
	cmplwi r3, 0x1
	bne .L__start_3
.L__start_2:
	bl __check_pad3
.L__start_3:
	bl StartupHook
	mr r3, r30
	mr r4, r31
	bl StartupHook
	bl __init_user
	cmpwi r29, 0x0
	beq .Lmain
	/* Print the version, and that the game waits. */
	lis r3, VersionText@h
	ori r3, r3, VersionText@l
	lis r4, __SN_Libsn_version@h
	ori r4, r4, __SN_Libsn_version@l
	lwz r4, 0x0(r4)
	bl OSReport
	lis r3, WaitingText@h
	ori r3, r3, WaitingText@l
	bl OSReport
	/* Go on at the next line with single steps on: the first one brings the game into the stub. */
	mfmsr r5
	ori r4, r5, 0x8000
	xori r4, r4, 0x8000
	mtmsr r4
	sync
	ori r5, r5, 0x200
	mtsrr1 r5
	lis r4, .Lmain@h
	ori r4, r4, .Lmain@l
	mtsrr0 r4
	rfi
.Lmain:
	mr r3, r30
	mr r4, r31
	bl main
	b exit
.endfn __start

/* Returns the arguments that the debugger or the disc loader left for main: r3 the count, r4 the list. The
 * list holds offsets, which become addresses here, and memory below it is taken from the game's heap. */
.fn ReadArguments, global
	lis r6, 0x8000
	ori r6, r6, 0xf4
	lwz r5, 0x0(r6)
	cmpwi r5, 0x0
	bne .LReadArguments_2
.LReadArguments_1:
	li r3, 0x0
	li r4, 0x0
	blr
.LReadArguments_2:
	lwz r6, 0x8(r5)
	cmpwi r6, 0x0
	beq .LReadArguments_1
	add r6, r5, r6
	lwz r3, 0x0(r6)
	cmpwi r3, 0x0
	beq .LReadArguments_1
	addi r4, r6, 0x4
	mtctr r3
.LReadArguments_3:
	addi r6, r6, 0x4
	lwz r7, 0x0(r6)
	add r7, r7, r5
	stw r7, 0x0(r6)
	bdnz .LReadArguments_3
	/* The heap ends below the arguments. */
	lis r5, 0x8000
	ori r5, r5, 0x34
	clrrwi r7, r4, 5
	stw r7, 0x0(r5)
	blr
.endfn ReadArguments

/* Restarts the console when all of these buttons are held on the controller at start-up. Nintendo's start-up
 * code has the same check; the name is from there. */
.fn __check_pad3, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r3, 0x8000
	lhz r0, 0x30e4(r3)
	andi. r0, r0, 0xeef
	cmpwi r0, 0xeef
	bne .L__check_pad3_1
	li r3, 0x0
	li r4, 0x0
	li r5, 0x0
	bl OSResetSystem
.L__check_pad3_1:
	lwz r0, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r0
	blr
.endfn __check_pad3

/* Clears the registers that say how packed numbers are loaded and stored. */
.fn ClearQuantizers, global
	li r3, 0x0
	mtspr GQR0, r3
	mtspr GQR1, r3
	mtspr GQR2, r3
	mtspr GQR3, r3
	mtspr GQR4, r3
	mtspr GQR5, r3
	mtspr GQR6, r3
	mtspr GQR7, r3
	blr
.endfn ClearQuantizers

/* Zeros for the float registers: a double, and from the second word on a pair of floats. */
.sym ZeroDouble, global
	.4byte 0
.sym ZeroPair, global
	.4byte 0, 0

/* Sets all float registers to zero, both halves where the processor has paired registers on. */
.fn ClearFloatRegisters, global
	mfmsr r3
	ori r3, r3, 0x2000
	mtmsr r3
	mfspr r3, HID2
	extrwi. r3, r3, 1, 2
	beq .LClearFloatRegisters_1
	lis r3, ZeroPair@h
	ori r3, r3, ZeroPair@l
	psq_l f0, 0x0(r3), 0, qr0
	ps_mr f1, f0
	ps_mr f2, f0
	ps_mr f3, f0
	ps_mr f4, f0
	ps_mr f5, f0
	ps_mr f6, f0
	ps_mr f7, f0
	ps_mr f8, f0
	ps_mr f9, f0
	ps_mr f10, f0
	ps_mr f11, f0
	ps_mr f12, f0
	ps_mr f13, f0
	ps_mr f14, f0
	ps_mr f15, f0
	ps_mr f16, f0
	ps_mr f17, f0
	ps_mr f18, f0
	ps_mr f19, f0
	ps_mr f20, f0
	ps_mr f21, f0
	ps_mr f22, f0
	ps_mr f23, f0
	ps_mr f24, f0
	ps_mr f25, f0
	ps_mr f26, f0
	ps_mr f27, f0
	ps_mr f28, f0
	ps_mr f29, f0
	ps_mr f30, f0
	ps_mr f31, f0
.LClearFloatRegisters_1:
	lis r3, ZeroDouble@h
	ori r3, r3, ZeroDouble@l
	lfd f0, 0x0(r3)
	fmr f1, f0
	fmr f2, f0
	fmr f3, f0
	fmr f4, f0
	fmr f5, f0
	fmr f6, f0
	fmr f7, f0
	fmr f8, f0
	fmr f9, f0
	fmr f10, f0
	fmr f11, f0
	fmr f12, f0
	fmr f13, f0
	fmr f14, f0
	fmr f15, f0
	fmr f16, f0
	fmr f17, f0
	fmr f18, f0
	fmr f19, f0
	fmr f20, f0
	fmr f21, f0
	fmr f22, f0
	fmr f23, f0
	fmr f24, f0
	fmr f25, f0
	fmr f26, f0
	fmr f27, f0
	fmr f28, f0
	fmr f29, f0
	fmr f30, f0
	fmr f31, f0
	mtfsf 255, f0
	blr
.endfn ClearFloatRegisters

/* Does nothing. Called twice before the game's constructors, the second time with main's arguments. */
.fn StartupHook, global
	blr
.endfn StartupHook

/* Turns the float unit on and sets up the paired registers, the float registers and the caches. The name
 * is from Nintendo's start-up code, which does the same. */
.fn __init_hardware, global
	mfmsr r0
	ori r0, r0, 0x2000
	mtmsr r0
	mflr r31
	bl __OSPSInit
	bl __OSFPRInit
	bl __OSCacheInit
	mtlr r31
	blr
.endfn __init_hardware
.balign 32, 0

.data
.balign 32
.obj WaitingText, global
	.asciz "Waiting for SN Debugger...\n"
.endobj WaitingText

.balign 32
.obj VersionText, global
	.asciz "<< libsn version %d >>\n"
.endobj VersionText

/* The library's version. The first name has the number in it, so that files built for another version
 * don't link. */
.balign 32
.obj __SN_Libsn_version_62, global
	.4byte 0
.endobj __SN_Libsn_version_62
.obj __SN_Libsn_version, global
	.4byte 62
.endobj __SN_Libsn_version

/* Nothing reads this. It has the linker keep tealeaf's file. */
.obj LinkFiddle, global
	.4byte __mod2i
	.4byte 0
.endobj LinkFiddle

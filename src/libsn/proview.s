/* SN ProDG's link to its own debug station, a box in one of the console's serial ports (EXI channel 2). The
 * debugger's stub (ppcdown.s), the file server (FSasync.c) and the fake disc drive (sndvd.c) talk to the
 * computer through it. Before each part of a message both sides wait for the other: the station answers 0
 * while it is busy, then 0xFF until it is ready.
 *
 * Hand-written assembly in SN's library, the same code as in emoose/re4 @ feb6805b (src/lib/proview.c). SN's
 * names are from there (Resident Evil 4's symbol file has them); the others are ours. */

.include "macros.inc"

/* The port's registers, from 0xcc000000. */
.set EXI2_CSR, 0x6828      /* chooses the device and its speed, and has the interrupts */
.set EXI2_ADDRESS, 0x682c  /* direct memory access: where */
.set EXI2_LENGTH, 0x6830   /* and how much */
.set EXI2_CONTROL, 0x6834  /* bit 0 starts a transfer and is set while it runs */
.set EXI2_DATA, 0x6838     /* up to four bytes that are sent or came without direct memory access */

.text
.balign 4

/* Opens the link. r3 is where to put the address of SN_pPending, the pointer to the flag that says that the
 * debugger wants something, r4 the function to call then. SN's station answers with "SNDL" and with the size
 * of its blocks. */
.fn SNInitComm, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x10(r1)
	stw r31, 0x8(r1)
	stw r30, 0xc(r1)
	addi r31, r4, 0x0
	addi r30, r3, 0x0
	bl OSDisableInterrupts
	lis r0, SN_Pending@h
	ori r0, r0, SN_Pending@l
	lis r4, SN_pPending@h
	ori r4, r4, SN_pPending@l
	stw r0, 0x0(r4)
	stw r4, 0x0(r30)
	addi r30, r3, 0x0
	lis r3, SN_Callback@h
	ori r3, r3, SN_Callback@l
	stw r31, 0x0(r3)
	lis r3, 0x1
	ori r3, r3, 0x8000
	bl __OSMaskInterrupts
	/* Stop everything on this port. */
	li r0, 0x0
	lis r3, 0xcc00
	stw r0, EXI2_CSR(r3)
.LSNInitComm_1:
	/* Say hello until the right station answers. */
	bl SNSelect
.LSNInitComm_2:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNInitComm_2
.LSNInitComm_3:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNInitComm_3
	bl SNWiggleSelect
	/* The setup command. */
	li r3, 0x0
	bl SNWrite8
	li r3, 0x0
	bl SNWrite8
	li r3, 0x4
	bl SNWrite8
	li r3, 0x80
	bl SNWrite8
	li r3, 0x0
	bl SNWrite8
	bl SNWiggleSelect
.LSNInitComm_4:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNInitComm_4
.LSNInitComm_5:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNInitComm_5
	bl SNWiggleSelect
	/* Its answer: the name and the block size, as a power of two. */
	bl SNRead32
	mr r5, r3
	bl SNRead32
	mr r6, r3
	/* Give the station time. */
	li r3, 0xf
	mtctr r3
.LSNInitComm_6:
	bdnz .LSNInitComm_6
	bl SNDeselect
	/* "SNDL" */
	lis r4, 0x534e
	ori r4, r4, 0x444c
	subf r5, r4, r5
	cmpwi r5, 0x0
	bne .LSNInitComm_1
	/* Keep the shift, the size, and two masks for what is left after whole blocks. */
	lis r3, SN_Block@h
	ori r3, r3, SN_Block@l
	stw r6, 0x0(r3)
	li r5, 0x1
	slw r5, r5, r6
	stw r5, 0x4(r3)
	li r5, -0x1
	subfic r4, r6, 0x20
	srw r5, r5, r4
	clrrwi r4, r5, 2
	stw r5, 0x8(r3)
	stw r4, 0xc(r3)
	mr r3, r30
	bl OSRestoreInterrupts
	lwz r31, 0x8(r1)
	lwz r30, 0xc(r1)
	lwz r0, 0x14(r1)
	addi r1, r1, 0x10
	mtlr r0
	blr
.endfn SNInitComm

/* Lets the debugger interrupt the game. */
.fn SNInitInterrupts, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r3, 0x1
	ori r3, r3, 0x8000
	bl __OSMaskInterrupts
	li r3, 0x40
	bl __OSMaskInterrupts
	/* 0x19 is the debugger's interrupt. */
	lis r4, SNHandler@h
	ori r4, r4, SNHandler@l
	li r3, 0x19
	bl __OSSetInterruptHandler
	li r3, 0x40
	bl __OSUnmaskInterrupts
	lwz r0, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r0
	blr
.endfn SNInitInterrupts

/* Asks how many bytes the debugger has sent. */
.fn SNQueryData, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	bl SNSelect
.LSNQueryData_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNQueryData_1
.LSNQueryData_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNQueryData_2
	bl SNWiggleSelect
	li r3, 0x1
	bl SNWrite8
	bl SNWiggleSelect
.LSNQueryData_3:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNQueryData_3
.LSNQueryData_4:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNQueryData_4
	bl SNWiggleSelect
	bl SNRead32
	mr r5, r3
	li r3, 0xf
	mtctr r3
.LSNQueryData_5:
	bdnz .LSNQueryData_5
	bl SNDeselect
	mr r3, r5
	lwz r0, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r0
	blr
.endfn SNQueryData

/* Reads r4 bytes to r3, in blocks as large as the station can take. */
.fn SNRead, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x18(r1)
	stw r31, 0x8(r1)
	stw r30, 0xc(r1)
	stw r29, 0x10(r1)
	stw r28, 0x14(r1)
	mr r31, r4
	mr r30, r3
	bl DCInvalidateRange
	bl SNSelect
.LSNRead_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNRead_1
.LSNRead_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNRead_2
	bl SNWiggleSelect
	li r3, 0x2
	bl SNWrite8
	/* Whole blocks first. */
	lis r3, SN_Block@h
	ori r3, r3, SN_Block@l
	lwz r4, 0x0(r3)
	srw r28, r31, r4
	cmpwi r28, 0x0
	bne .LSNRead_3
	lwz r4, 0x8(r3)
	and. r28, r31, r4
	beq .LSNRead_13
	b .LSNRead_6
.LSNRead_3:
	bl SNWiggleSelect
.LSNRead_4:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNRead_4
.LSNRead_5:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNRead_5
	bl SNWiggleSelect
	lis r5, SN_Block@h
	ori r5, r5, SN_Block@l
	lwz r5, 0x4(r5)
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	stw r5, EXI2_LENGTH(r29)
	li r3, 0x3
	stw r3, EXI2_CONTROL(r29)
	bl SNSync
	add r30, r30, r5
	subi r28, r28, 0x1
	cmpwi r28, 0x0
	bne .LSNRead_3
	lis r5, SN_Block@h
	ori r5, r5, SN_Block@l
	lwz r5, 0x8(r5)
	and. r28, r31, r5
	beq .LSNRead_13
.LSNRead_6:
	bl SNWiggleSelect
.LSNRead_7:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNRead_7
.LSNRead_8:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNRead_8
	bl SNWiggleSelect
	/* Then what is left, down to 32 bytes. */
	lis r5, SN_Block@h
	ori r5, r5, SN_Block@l
	lwz r5, 0xc(r5)
	and r29, r31, r5
	andi. r29, r29, 0xffe0
	beq .LSNRead_9
	lis r28, 0xcc00
	stw r30, EXI2_ADDRESS(r28)
	stw r29, EXI2_LENGTH(r28)
	li r3, 0x3
	stw r3, EXI2_CONTROL(r28)
	add r30, r30, r29
	andi. r29, r29, 0x1f
	bl SNSync
.LSNRead_9:
	/* Then words. */
	andi. r28, r31, 0x1c
	beq .LSNRead_11
	li r29, 0x0
.LSNRead_10:
	bl SNRead32
	stwx r3, r30, r29
	addi r29, r29, 0x4
	cmpw r29, r28
	blt .LSNRead_10
	add r30, r30, r29
.LSNRead_11:
	/* Then bytes. */
	andi. r28, r31, 0x3
	beq .LSNRead_13
	li r29, 0x0
.LSNRead_12:
	bl SNRead8
	stbx r3, r30, r29
	addi r29, r29, 0x1
	cmpw r29, r28
	blt .LSNRead_12
.LSNRead_13:
	/* Give the station time. */
	li r3, 0xf
	mtctr r3
.LSNRead_14:
	bdnz .LSNRead_14
	bl SNDeselect
	li r3, 0x0
	lwz r31, 0x8(r1)
	lwz r30, 0xc(r1)
	lwz r29, 0x10(r1)
	lwz r28, 0x14(r1)
	lwz r0, 0x1c(r1)
	addi r1, r1, 0x18
	mtlr r0
	blr
.endfn SNRead

/* Writes r4 bytes from r3, in blocks of 0x200. */
.fn SNWrite, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x18(r1)
	stw r31, 0x8(r1)
	stw r30, 0xc(r1)
	stw r29, 0x10(r1)
	stw r28, 0x14(r1)
	mr r31, r4
	mr r30, r3
	bl DCFlushRange
	bl SNSelect
.LSNWrite_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNWrite_1
.LSNWrite_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNWrite_2
	bl SNWiggleSelect
	li r3, 0x3
	bl SNWrite8
	srwi r3, r31, 8
	bl SNWrite8
	mr r3, r31
	bl SNWrite8
	/* Whole blocks first. */
	srwi r28, r31, 9
	cmpwi r28, 0x0
	bne .LSNWrite_3
	andi. r28, r31, 0x1ff
	beq .LSNWrite_13
	b .LSNWrite_6
.LSNWrite_3:
	bl SNWiggleSelect
.LSNWrite_4:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNWrite_4
.LSNWrite_5:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNWrite_5
	bl SNWiggleSelect
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	li r5, 0x200
	stw r5, EXI2_LENGTH(r29)
	li r3, 0x7
	stw r3, EXI2_CONTROL(r29)
	bl SNSync
	add r30, r30, r5
	subi r28, r28, 0x1
	cmpwi r28, 0x0
	bne .LSNWrite_3
	andi. r28, r31, 0x1ff
	beq .LSNWrite_13
.LSNWrite_6:
	bl SNWiggleSelect
.LSNWrite_7:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNWrite_7
.LSNWrite_8:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNWrite_8
	bl SNWiggleSelect
	/* Then what is left, down to 32 bytes. */
	andi. r29, r31, 0x1e0
	beq .LSNWrite_9
	lis r28, 0xcc00
	stw r30, EXI2_ADDRESS(r28)
	stw r29, EXI2_LENGTH(r28)
	li r3, 0x7
	stw r3, EXI2_CONTROL(r28)
	add r30, r30, r29
	andi. r29, r29, 0x1f
	bl SNSync
.LSNWrite_9:
	/* Then words. */
	andi. r28, r31, 0x1c
	beq .LSNWrite_11
	li r29, 0x0
.LSNWrite_10:
	lwzx r3, r30, r29
	bl SNWrite32
	addi r29, r29, 0x4
	cmpw r29, r28
	blt .LSNWrite_10
	add r30, r30, r29
.LSNWrite_11:
	/* Then bytes. */
	andi. r28, r31, 0x3
	beq .LSNWrite_13
	li r29, 0x0
.LSNWrite_12:
	lbzx r3, r30, r29
	bl SNWrite8
	addi r29, r29, 0x1
	cmpw r29, r28
	blt .LSNWrite_12
.LSNWrite_13:
	/* Give the station time. */
	li r3, 0xf
	mtctr r3
.LSNWrite_14:
	bdnz .LSNWrite_14
	bl SNDeselect
	li r3, 0x0
	lwz r31, 0x8(r1)
	lwz r30, 0xc(r1)
	lwz r29, 0x10(r1)
	lwz r28, 0x14(r1)
	lwz r0, 0x1c(r1)
	addi r1, r1, 0x18
	mtlr r0
	blr
.endfn SNWrite

/* The stub calls SNOpen once the link is open. Neither does anything. */
.fn SNOpen, global
	blr
.endfn SNOpen

.fn SNClose, global
	blr
.endfn SNClose

/* The debugger's interrupt: sets the flag and calls the function that SNInitComm was given. */
.fn SNHandler, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	li r0, 0x1000
	lis r5, 0xcc00
	stw r0, 0x3000(r5)
	lis r5, SN_Callback@h
	ori r5, r5, SN_Callback@l
	lwz r5, 0x0(r5)
	cmpwi r5, 0x0
	beq .LSNHandler_1
	mtlr r5
	lis r5, SN_Pending@h
	ori r5, r5, SN_Pending@l
	li r0, 0x1
	stb r0, 0x0(r5)
	blrl
.LSNHandler_1:
	lwz r0, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r0
	blr
.endfn SNHandler

/* Starts to talk to the station. */
.fn SNSelect, global
	lis r4, 0xcc00
	lwz r3, EXI2_CSR(r4)
	andi. r3, r3, 0x5
	ori r3, r3, 0xd0
	stw r3, EXI2_CSR(r4)
	blr
.endfn SNSelect

/* Ends the talk. */
.fn SNDeselect, global
	lis r4, 0xcc00
	lwz r3, EXI2_CSR(r4)
	andi. r3, r3, 0x5
	stw r3, EXI2_CSR(r4)
	blr
.endfn SNDeselect

/* Ends it and starts again, which tells the station that one part is over. */
.fn SNWiggleSelect, global
	lis r4, 0xcc00
	lwz r5, EXI2_CSR(r4)
	andi. r5, r5, 0x5
	stw r5, EXI2_CSR(r4)
	li r3, 0x6
	mtctr r3
.LSNWiggleSelect_1:
	bdnz .LSNWiggleSelect_1
	ori r5, r5, 0xd0
	stw r5, EXI2_CSR(r4)
	blr
.endfn SNWiggleSelect

/* Waits until the transfer is done. */
.fn SNSync, global
	lis r4, 0xcc00
.LSNSync_1:
	lwz r3, EXI2_CONTROL(r4)
	clrlwi. r3, r3, 31
	bne .LSNSync_1
	blr
.endfn SNSync

/* Reads a byte. */
.fn SNRead8, global
	mflr r4
	stw r4, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r4, 0xcc00
	li r3, 0x0
	stw r3, EXI2_DATA(r4)
	li r3, 0x1
	stw r3, EXI2_CONTROL(r4)
	bl SNSync
	lis r4, 0xcc00
	lwz r3, EXI2_DATA(r4)
	srwi r3, r3, 24
	lwz r4, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r4
	blr
.endfn SNRead8

/* Writes a byte. */
.fn SNWrite8, global
	mflr r4
	stw r4, 0x4(r1)
	stwu r1, -0x8(r1)
	slwi r3, r3, 24
	lis r4, 0xcc00
	stw r3, EXI2_DATA(r4)
	li r3, 0x5
	stw r3, EXI2_CONTROL(r4)
	bl SNSync
	lwz r4, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r4
	blr
.endfn SNWrite8

/* Reads a word. */
.fn SNRead32, global
	mflr r4
	stw r4, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r4, 0xcc00
	li r3, 0x0
	stw r3, EXI2_DATA(r4)
	li r3, 0x31
	stw r3, EXI2_CONTROL(r4)
	bl SNSync
	lis r4, 0xcc00
	lwz r3, EXI2_DATA(r4)
	lwz r4, 0xc(r1)
	addi r1, r1, 0x8
	mtlr r4
	blr
.endfn SNRead32

/* Writes a word. */
.fn SNWrite32, global
	mflr r4
	stw r4, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r4, 0xcc00
	stw r3, EXI2_DATA(r4)
	li r3, 0x35
	stw r3, EXI2_CONTROL(r4)
	bl SNSync
	addi r1, r1, 0x8
	lwz r4, 0x4(r1)
	mtlr r4
	blr
.endfn SNWrite32

/* The fake disc drive and the file server read and write in steps of their own. This starts a read. */
.fn SNDVDRead_init, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	bl SNSelect
.LSNDVDRead_init_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDRead_init_1
.LSNDVDRead_init_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDRead_init_2
	bl SNWiggleSelect
	li r3, 0x2
	bl SNWrite8
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDRead_init

/* Reads the next block, without waiting for it. */
.fn SNDVDReadAsync_next, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r4
	mr r30, r3
	bl SNWiggleSelect
.LSNDVDReadAsync_next_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDReadAsync_next_1
.LSNDVDReadAsync_next_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDReadAsync_next_2
	bl SNWiggleSelect
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	stw r31, EXI2_LENGTH(r29)
	li r3, 0x3
	stw r3, EXI2_CONTROL(r29)
	/* Have an interrupt at the end. */
	lwz r3, EXI2_CSR(r29)
	ori r3, r3, 0xc
	stw r3, EXI2_CSR(r29)
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDReadAsync_next

/* Reads the next block and waits for it. */
.fn SNDVDReadSync_next, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r4
	mr r30, r3
	bl SNWiggleSelect
.LSNDVDReadSync_next_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDReadSync_next_1
.LSNDVDReadSync_next_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDReadSync_next_2
	bl SNWiggleSelect
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	stw r31, EXI2_LENGTH(r29)
	li r3, 0x3
	stw r3, EXI2_CONTROL(r29)
	bl SNSync
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDReadSync_next

/* Starts to write r3 bytes. */
.fn SNDVDWrite_init, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r3
	bl SNSelect
.LSNDVDWrite_init_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDWrite_init_1
.LSNDVDWrite_init_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDWrite_init_2
	bl SNWiggleSelect
	li r3, 0x3
	bl SNWrite8
	srwi r3, r31, 8
	bl SNWrite8
	mr r3, r31
	bl SNWrite8
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDWrite_init

/* Writes the next block, without waiting for it. */
.fn SNDVDWriteAsync_next, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r4
	mr r30, r3
	bl SNWiggleSelect
.LSNDVDWriteAsync_next_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDWriteAsync_next_1
.LSNDVDWriteAsync_next_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDWriteAsync_next_2
	bl SNWiggleSelect
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	stw r31, EXI2_LENGTH(r29)
	li r3, 0x7
	stw r3, EXI2_CONTROL(r29)
	/* Have an interrupt at the end. */
	lwz r3, EXI2_CSR(r29)
	ori r3, r3, 0xc
	stw r3, EXI2_CSR(r29)
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDWriteAsync_next

/* Writes the next block and waits for it. */
.fn SNDVDWriteSync_next, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r4
	mr r30, r3
	bl SNWiggleSelect
.LSNDVDWriteSync_next_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDWriteSync_next_1
.LSNDVDWriteSync_next_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDWriteSync_next_2
	bl SNWiggleSelect
	lis r29, 0xcc00
	stw r30, EXI2_ADDRESS(r29)
	stw r31, EXI2_LENGTH(r29)
	li r3, 0x7
	stw r3, EXI2_CONTROL(r29)
	bl SNSync
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDWriteSync_next

/* Writes a short block, at most 31 bytes, without direct memory access, and ends the talk. */
.fn SNDVDWriteNoDMA_next, global
	mflr r0
	stwu r1, -0x18(r1)
	stw r0, 0x1c(r1)
	stmw r28, 0x8(r1)
	mr r31, r4
	mr r30, r3
	bl SNWiggleSelect
.LSNDVDWriteNoDMA_next_1:
	bl SNRead8
	cmpwi r3, 0x0
	beq .LSNDVDWriteNoDMA_next_1
.LSNDVDWriteNoDMA_next_2:
	bl SNWiggleSelect
	bl SNRead8
	cmpwi r3, 0xff
	beq .LSNDVDWriteNoDMA_next_2
	bl SNWiggleSelect
	andi. r28, r31, 0x1c
	beq .LSNDVDWriteNoDMA_next_4
	li r29, 0x0
.LSNDVDWriteNoDMA_next_3:
	lwzx r3, r30, r29
	bl SNWrite32
	addi r29, r29, 0x4
	cmpw r29, r28
	blt .LSNDVDWriteNoDMA_next_3
	add r30, r30, r29
.LSNDVDWriteNoDMA_next_4:
	andi. r28, r31, 0x3
	beq .LSNDVDWriteNoDMA_next_6
	li r29, 0x0
.LSNDVDWriteNoDMA_next_5:
	lbzx r3, r30, r29
	bl SNWrite8
	addi r29, r29, 0x1
	cmpw r29, r28
	blt .LSNDVDWriteNoDMA_next_5
.LSNDVDWriteNoDMA_next_6:
	li r3, 0xf
	mtctr r3
.LSNDVDWriteNoDMA_next_7:
	bdnz .LSNDVDWriteNoDMA_next_7
	bl SNDeselect
	lwz r0, 0x1c(r1)
	mtlr r0
	lmw r28, 0x8(r1)
	addi r1, r1, 0x18
	blr
.endfn SNDVDWriteNoDMA_next

.data
.balign 8
/* The function to call when the debugger wants something. */
.obj SN_Callback, global
	.4byte 0
.endobj SN_Callback

/* The address of the flag below. */
.obj SN_pPending, global
	.4byte 0
.endobj SN_pPending
.obj SN_Pending, global
	.byte 0
.endobj SN_Pending
.balign 8

.bss
/* The size of the station's blocks: the power of two, the size, and masks for the rest of a number, with
 * and without the last two bits. */
.balign 32
.obj SN_Block, global
	.space 0x10
.endobj SN_Block
.balign 32

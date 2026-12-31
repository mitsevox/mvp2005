/* SN ProDG's debugger stub: the part of SN's debugger that is linked into the game. An exception or a
 * message from the debugger stops the game here; its registers are kept, and the debugger can read and write
 * them and the memory until it lets the game go on. In a game started from a disc none of it is active.
 *
 * Hand-written assembly in SN's library, the same code as in emoose/re4 @ feb6805b (src/lib/ppcdown.c). SN's
 * names are from there (Resident Evil 4's symbol file has them); the others are ours.
 *
 * While the game is stopped r31 is the stub's state, and r28 to r30 keep a routine's values and its return
 * address: the routines below use the stack only where the game calls them. */

.include "macros.inc"

/* The stub keeps the game's registers and its own variables in one block. Registers take eight bytes each. */
.set ST_GPR, 0x0
.set ST_FPR, 0x100
.set ST_FPSCR, 0x200
.set ST_GQR, 0x208
.set ST_PS, 0x248  /* the float registers again, as pairs */
.set ST_XER, 0x348
.set ST_CTR, 0x350
.set ST_LR, 0x358
.set ST_CR, 0x360
.set ST_MSR, 0x368
.set ST_SRR0, 0x370
.set ST_SRR1, 0x378
.set ST_HID0, 0x380
.set ST_HID1, 0x388
.set ST_HID2, 0x390
.set ST_IBAT0U, 0x398
.set ST_IBAT0L, 0x3a0
.set ST_IBAT1U, 0x3a8
.set ST_IBAT1L, 0x3b0
.set ST_IBAT2U, 0x3b8
.set ST_IBAT2L, 0x3c0
.set ST_IBAT3U, 0x3c8
.set ST_IBAT3L, 0x3d0
.set ST_DBAT0U, 0x3d8
.set ST_DBAT0L, 0x3e0
.set ST_DBAT1U, 0x3e8
.set ST_DBAT1L, 0x3f0
.set ST_DBAT2U, 0x3f8
.set ST_DBAT2L, 0x400
.set ST_DBAT3U, 0x408
.set ST_DBAT3L, 0x410
.set ST_SPRG0, 0x418
.set ST_SPRG1, 0x420
.set ST_SPRG2, 0x428
.set ST_SPRG3, 0x430
.set ST_DAR, 0x438
.set ST_DSISR, 0x440
.set ST_EAR, 0x448
.set ST_DABR, 0x450
.set ST_TBL, 0x458
.set ST_TBU, 0x460
.set ST_L2CR, 0x468
.set ST_DEC, 0x470
.set ST_IABR, 0x478
.set ST_PMC1, 0x480
.set ST_PMC2, 0x488
.set ST_PMC3, 0x490
.set ST_PMC4, 0x498
.set ST_SIA, 0x4a0
.set ST_MMCR0, 0x4a8
.set ST_MMCR1, 0x4b0
.set ST_THRM1, 0x4b8
.set ST_THRM2, 0x4c0
.set ST_THRM3, 0x4c8
.set ST_ICTC, 0x4d0
.set ST_SDR1, 0x4d8
.set ST_PVR, 0x4e0
.set ST_OTHER_BYTES, 0x4e4  /* of the eight bytes at the watchpoint, those that the debugger did not ask for */
.set ST_DMA_U, 0x4e8
.set ST_DMA_L, 0x4f0
.set ST_WPAR, 0x4f8
.set ST_SR, 0x500
.set ST_EXCEPTION, 0x580  /* the number of the exception */
.set ST_CLEARED, 0x688  /* three words that are only cleared */
.set ST_COMMS, 0x694  /* the functions of the link: this one opens it and gets DBcallback */
.set ST_COMMS_INTERRUPTS, 0x698  /* turns its interrupt on */
.set ST_COMMS_QUERY, 0x69c  /* returns how many bytes have come */
.set ST_COMMS_READ, 0x6a0  /* reads */
.set ST_COMMS_WRITE, 0x6a4  /* writes */
.set ST_COMMS_OPEN, 0x6a8  /* called once the link is open; it does nothing in all three links */
.set ST_COMMS_CLOSE, 0x6ac  /* never called; it does nothing either */
.set ST_PENDING, 0x6b0  /* the address of the link's pointer to its flag for a message that has come */
.set ST_BYTES_WAITING, 0x6b4  /* how many bytes have come */
.set ST_BYTES_READ, 0x6b8  /* how many of them fit in the packet */
.set ST_RUNNING, 0x6bc  /* 1: the game is not stopped and only lets a command in */
.set ST_STEP_ADDRESS, 0x6c0  /* the instruction that DBcallback lets the game run */
.set ST_STEP_REGISTER, 0x6c4  /* the place above of the register that it changes */
.set ST_PROTECTION, 0x6c8  /* the memory protection of the game */
.set ST_LINK, 0x6cc  /* the kind of link, as given to SNDebugInit */
.set ST_STATION, 0x6d0  /* 1: SN's own debug station */
.set ST_BOOTED, 0x6d4  /* 1: the debugger started the game */
.set ST_TEXT_LENGTH, 0x6d8  /* characters of text that wait to be sent, and their number */
.set ST_TEXT, 0x6d9
.set ST_COPYING, 0x6ec  /* 1 while CopyMemory runs */
.set ST_SKIPPING, 0x6f0  /* 1 while the game steps over an instruction with the watchpoint off */
.set ST_SKIPPED_DABR, 0x6f4  /* the watchpoint */
.set ST_PACKET, 0x700  /* a packet: the command, */
.set ST_PACKET_PARAMETER, 0x701  /* its parameter, */
.set ST_PACKET_LENGTH, 0x702  /* the number of bytes behind it, low byte first, */
.set ST_PACKET_ADDRESS, 0x704  /* an address, low byte first, */
.set ST_PACKET_DATA, 0x708  /* and the bytes, up to 0x8000 */

/* The thread context of the SDK (OSContext). */
.set CTX_FPR, 0x90
.set CTX_FPSCR, 0x190
.set CTX_SRR0, 0x198
.set CTX_SRR1, 0x19c
.set CTX_STATE, 0x1a2  /* bit 0: the context holds float registers */
.set CTX_PS, 0x1c8

/* Low memory that the vector code uses, by its real address. */
.set LOW_VECTOR, 0xde8
.set LOW_LR, 0xdec
.set LOW_SRR1, 0xdf0
.set LOW_SRR0, 0xdf4
.set LOW_R31, 0xdf8

/* The clock, as the game may read it. */
.set TBL, 0x11c
.set TBU, 0x11d

.text
.balign 32

/* Copies r5 bytes from r4 to r3, by words if everything is aligned. Returns 1. If the copy touches memory
 * that is not there, DSIentry sends the processor to the end of this routine, and it returns 0. */
.fn CopyMemory, global
	li r6, 0x1
	stw r6, ST_COPYING(r31)
	andi. r6, r3, 0x3
	bne .Lbytes
	andi. r6, r4, 0x3
	bne .Lbytes
	andi. r6, r5, 0x3
	bne .Lbytes
	subi r3, r3, 0x4
	subi r4, r4, 0x4
	add r5, r5, r4
.Lnext_word:
	lwzu r6, 0x4(r4)
	stwu r6, 0x4(r3)
	cmplw r4, r5
	blt .Lnext_word
	li r6, 0x0
	stw r6, ST_COPYING(r31)
	li r3, 0x1
	blr
.Lbytes:
	subi r3, r3, 0x1
	subi r4, r4, 0x1
	add r5, r5, r4
.Lnext_byte:
	lbzu r6, 0x1(r4)
	stbu r6, 0x1(r3)
	cmplw r4, r5
	blt .Lnext_byte
	li r6, 0x0
	stw r6, ST_COPYING(r31)
	li r3, 0x1
	blr
.Lfailed:
	/* The copy failed. */
	li r6, 0x0
	stw r6, ST_COPYING(r31)
	li r3, 0x0
	blr
.endfn CopyMemory

/* Called when the debugger wants the game's attention, with the interrupted context in r4. If the debugger
 * has sent something, the game is set to stop after one more instruction, which brings it into the stub.
 * If the file server has a transfer under way, only the next step of that is done. */
.fn DBcallback, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x10(r1)
	stw r31, 0x8(r1)
	stw r4, 0xc(r1)
	/* Nothing to do while the game stands still. */
	lis r6, bInStub@h
	ori r6, r6, bInStub@l
	lwz r5, 0x0(r6)
	cmpwi r5, 0x0
	bne .LDBcallback_4
	lis r3, g_nRWasyncPhase@h
	ori r3, r3, g_nRWasyncPhase@l
	lwz r3, 0x0(r3)
	cmpwi r3, 0x0
	beq .LDBcallback_1
	bl PCrwAsyncNextPh
	b .LDBcallback_4
.LDBcallback_1:
	/* The SDK's two links only call when there is something. */
	lis r31, StubState@h
	ori r31, r31, StubState@l
	lwz r3, ST_LINK(r31)
	cmpwi r3, 0x2
	beq .LDBcallback_2
	cmpwi r3, 0x3
	beq .LDBcallback_2
	lwz r0, ST_COMMS_QUERY(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq .LDBcallback_4
.LDBcallback_2:
	/* Stop after the next instruction. */
	lwz r4, 0xc(r1)
	lwz r5, CTX_SRR1(r4)
	ori r5, r5, 0x400
	stw r5, CTX_SRR1(r4)
	li r5, 0x1
	stw r5, ST_RUNNING(r31)
	/* If the game was about to turn interrupts off, start that function again. It copies the machine state to a
	 * register, and with it the single-step bit, so note which register to clear afterwards. */
	lwz r10, CTX_SRR0(r4)
	lis r7, OSDisableInterrupts@h
	ori r7, r7, OSDisableInterrupts@l
	cmplw r10, r7
	blt .LDBcallback_3
	lis r8, OSDisableInterrupts+0xC@h
	ori r8, r8, OSDisableInterrupts+0xC@l
	cmplw r10, r8
	bgt .LDBcallback_3
	stw r7, CTX_SRR0(r4)
	mr r10, r7
.LDBcallback_3:
	lwz r7, 0x0(r10)
	rlwinm r9, r7, 0, 11, 5
	lis r8, 0x7c00
	ori r8, r8, 0xa6
	cmpw r9, r8
	bne .LDBcallback_4
	rlwinm r7, r7, 14, 24, 28
	stw r7, ST_STEP_REGISTER(r31)
	stw r10, ST_STEP_ADDRESS(r31)
.LDBcallback_4:
	lwz r31, 0x8(r1)
	lwz r0, 0x14(r1)
	addi r1, r1, 0x10
	mtlr r0
	blr
.endfn DBcallback

/* Called by the SDK when the debugger may interrupt the game. Turns the link's interrupt on, and for SN's
 * own debug station also the parts that read files and fake the disc drive. */
.fn EnableMetroTRKInterrupts, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x10(r1)
	stw r31, 0x8(r1)
	lis r31, StubState@h
	ori r31, r31, StubState@l
	li r5, 0x0
	stw r5, ST_RUNNING(r31)
	lwz r0, ST_COMMS_INTERRUPTS(r31)
	mtlr r0
	blrl
	mr r4, r3
	lis r3, IntModeText@h
	ori r3, r3, IntModeText@l
	bl OSReport
	lwz r3, ST_LINK(r31)
	cmpwi r3, 0x4
	bne .LEnableMetroTRKInterrupts_1
	bl SNInitEXI2TCHandler
	bl SNDVDEmuInitDSIHandler
.LEnableMetroTRKInterrupts_1:
	lwz r31, 0x8(r1)
	addi r1, r1, 0x10
	lwz r0, 0x4(r1)
	mtlr r0
	blr
.endfn EnableMetroTRKInterrupts

/* Sets the stub up before the game starts. r3 says how the console is linked to the debugger: 2 the SDK's
 * EXI2 interface, 3 the SDK's debugger interface, 4 SN's own station. Returns 1 for any other link. */
.fn SNDebugInit, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x10(r1)
	stw r31, 0x8(r1)
	lis r31, StubState@h
	ori r31, r31, StubState@l
	stw r3, ST_LINK(r31)
	li r5, 0x0
	stw r5, ST_STATION(r31)
	lis r4, CommsEXI2@h
	ori r4, r4, CommsEXI2@l
	cmpwi r3, 0x2
	beq .LSNDebugInit_2
	lis r4, CommsDB@h
	ori r4, r4, CommsDB@l
	cmpwi r3, 0x3
	beq .LSNDebugInit_2
	lis r4, CommsSN@h
	ori r4, r4, CommsSN@l
	cmpwi r3, 0x4
	bne .LSNDebugInit_1
	li r5, 0x1
	stw r5, ST_STATION(r31)
	/* Printing goes through the stub: WriteUARTN becomes the invalid instruction 3, and InitializeUART returns 0
	 * at once. */
	lis r3, WriteUARTN@h
	ori r3, r3, WriteUARTN@l
	li r5, 0x3
	stw r5, 0x0(r3)
	lis r5, 0x4e80
	ori r5, r5, 0x20
	stw r5, 0x4(r3)
	lis r3, InitializeUART@h
	ori r3, r3, InitializeUART@l
	lis r5, 0x3860
	stw r5, 0x0(r3)
	lis r5, 0x4e80
	ori r5, r5, 0x20
	stw r5, 0x4(r3)
	/* The station also fakes the disc drive. */
	lis r3, 0x8000
	ori r3, r3, 0xf4
	lwz r3, 0x0(r3)
	subi r3, r3, 0x4
	lwz r3, 0x0(r3)
	bl SNDVDEmuInit
	b .LSNDebugInit_2
.LSNDebugInit_1:
	li r3, 0x1
	addi r1, r1, 0x10
	lwz r0, 0x4(r1)
	mtlr r0
	blr
.LSNDebugInit_2:
	/* Take the functions of the link that was chosen. */
	addi r3, r31, ST_COMMS
	li r5, 0x1c
	bl CopyMemory
	li r5, 0x0
	stw r5, ST_RUNNING(r31)
	addi r3, r31, ST_PENDING
	stw r5, 0x0(r3)
	/* Open the link. */
	lis r4, DBcallback@h
	ori r4, r4, DBcallback@l
	lwz r0, ST_COMMS(r31)
	mtlr r0
	blrl
	lwz r0, ST_COMMS_OPEN(r31)
	mtlr r0
	blrl
	/* The exceptions to take over, and which ones the SDK must leave alone. */
	lis r3, 0x4
	ori r3, r3, 0x1040
	li r4, 0x1440
	lis r5, SN_DSI@h
	ori r5, r5, SN_DSI@l
	lwz r5, 0x0(r5)
	cmpwi r5, 0x0
	beq .LSNDebugInit_3
	lis r5, g_hDVD@h
	ori r5, r5, g_hDVD@l
	lwz r5, 0x0(r5)
	cmpwi r5, 0x0
	bne .LSNDebugInit_3
	ori r3, r3, 0x4
	ori r4, r4, 0x4
.LSNDebugInit_3:
	lis r5, SN_ISI@h
	ori r5, r5, SN_ISI@l
	lwz r5, 0x0(r5)
	cmpwi r5, 0x0
	beq .LSNDebugInit_4
	ori r3, r3, 0x8
	ori r4, r4, 0x8
.LSNDebugInit_4:
	lis r5, SN_ALIGNMENT@h
	ori r5, r5, SN_ALIGNMENT@l
	lwz r5, 0x0(r5)
	cmpwi r5, 0x0
	beq .LSNDebugInit_5
	ori r3, r3, 0x20
	ori r4, r4, 0x20
.LSNDebugInit_5:
	bl InstallVectors
	li r3, 0x0
	stw r3, ST_CLEARED(r31)
	stw r3, ST_CLEARED+4(r31)
	stw r3, ST_CLEARED+8(r31)
	/* If PPCHalt is the SDK's, let it call the stub: its nop becomes the invalid instruction 1. */
	lis r5, PPCHalt@h
	ori r5, r5, PPCHalt@l
	lis r3, HaltCode@h
	ori r3, r3, HaltCode@l
.LSNDebugInit_6:
	lwz r4, 0x0(r3)
	cmpwi r4, -0x1
	beq .LSNDebugInit_7
	lwz r6, 0x0(r5)
	cmplw r6, r4
	bne .LSNDebugInit_8
	addi r3, r3, 0x4
	addi r5, r5, 0x4
	b .LSNDebugInit_6
.LSNDebugInit_7:
	lis r3, PPCHalt@h
	ori r3, r3, PPCHalt@l
	li r31, 0x1
	stw r31, 0xc(r3)
.LSNDebugInit_8:
	bl snInitFileserver
	/* The changed code must reach the processor. */
	lis r3, WriteUARTN@h
	ori r3, r3, WriteUARTN@l
	li r4, 0x100
	bl DCFlushRange
	lis r3, InitializeUART@h
	ori r3, r3, InitializeUART@l
	li r4, 0x100
	bl DCFlushRange
	lis r3, PCinit@h
	ori r3, r3, PCinit@l
	li r4, 0x100
	bl DCFlushRange
	lis r3, PPCHalt@h
	ori r3, r3, PPCHalt@l
	li r4, 0x100
	bl DCFlushRange
	lis r3, WriteUARTN@h
	ori r3, r3, WriteUARTN@l
	li r4, 0x100
	bl ICInvalidateRange
	lis r3, InitializeUART@h
	ori r3, r3, InitializeUART@l
	li r4, 0x100
	bl ICInvalidateRange
	lis r3, PCinit@h
	ori r3, r3, PCinit@l
	li r4, 0x100
	bl ICInvalidateRange
	lis r3, PPCHalt@h
	ori r3, r3, PPCHalt@l
	li r4, 0x100
	bl ICInvalidateRange
	lwz r31, 0x8(r1)
	addi r1, r1, 0x10
	lwz r0, 0x4(r1)
	mtlr r0
	blr
.endfn SNDebugInit

/* Notes that the debugger started the game; cmdStatus reports it. */
.fn SNDebugBoot, global
	lis r3, StubState@h
	ori r3, r3, StubState@l
	li r4, 0x1
	stw r4, ST_BOOTED(r3)
	blr
.endfn SNDebugBoot

/* Waits for a command and runs it. While the game is stopped the next one follows; otherwise the game
 * goes on. */
.fn CommandLoop, global
	li r3, 0x0
	stw r3, ST_BYTES_WAITING(r31)
.LCommandLoop_1:
	lwz r0, ST_COMMS_QUERY(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq .LCommandLoop_1
	stw r3, ST_BYTES_WAITING(r31)
	/* No more than a packet holds. */
	cmplwi r3, 0x8008
	ble .LCommandLoop_2
	lis r3, 0x0
	ori r3, r3, 0x8008
.LCommandLoop_2:
	mr r4, r3
	stw r4, ST_BYTES_READ(r31)
	addi r3, r31, ST_PACKET
	lwz r0, ST_COMMS_READ(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq .LCommandLoop_4
	lis r3, ReadErrorText@h
	ori r3, r3, ReadErrorText@l
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LCommandLoop_3
	bl OSReport
	b .LCommandLoop_7
.LCommandLoop_3:
	bl proviewtty
	b .LCommandLoop_7
.LCommandLoop_4:
	lwz r3, ST_BYTES_WAITING(r31)
	lwz r4, ST_BYTES_READ(r31)
	subf r3, r4, r3
	stw r3, ST_BYTES_WAITING(r31)
	lbz r3, ST_PACKET(r31)
	cmplwi r3, 0x14
	blt .LCommandLoop_6
	lis r3, BadCommandText@h
	ori r3, r3, BadCommandText@l
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LCommandLoop_5
	bl OSReport
	b .LCommandLoop_7
.LCommandLoop_5:
	bl proviewtty
	b .LCommandLoop_7
.LCommandLoop_6:
	/* Run the command. */
	lis r4, bConnected@h
	ori r4, r4, bConnected@l
	li r5, 0x1
	stw r5, 0x0(r4)
	slwi r3, r3, 2
	lis r4, CommandTable@h
	ori r4, r4, CommandTable@l
	lwzx r5, r3, r4
	mtlr r5
	blrl
.LCommandLoop_7:
	/* A stopped game stays here until cmdGo. */
	lwz r5, ST_RUNNING(r31)
	cmpwi r5, 0x0
	beq CommandLoop
	b cmdGo
.endfn CommandLoop

/* Commands that could not send their answer end here. */
.fn CommsError, global
	lis r3, CommsErrorText@h
	ori r3, r3, CommsErrorText@l
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LCommsError_1
	bl OSReport
	b .LCommsError_2
.LCommsError_1:
	bl proviewtty
.LCommsError_2:
	mtlr r30
	blr
.endfn CommsError

/* Command 0, and the numbers without a command. */
.fn cmdNop, global
	blr
.endfn cmdNop

/* Command 6: stop. Sends the command back, and then the message that the game has stopped. */
.fn cmdStop, global
	mflr r30
	addi r3, r31, ST_PACKET
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	lis r3, StoppedPacket@h
	ori r3, r3, StoppedPacket@l
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	li r5, 0x0
	stw r5, ST_RUNNING(r31)
	mtlr r30
	blr
.endfn cmdStop

/* Command 1: writes to the saved registers. The address is an offset into the stub's state. */
.fn cmdWriteRegisters, global
	mflr r30
	li r6, ST_PACKET_ADDRESS
	lwbrx r3, r6, r31
	addi r4, r31, 0x0
	add r3, r3, r4
	addi r4, r31, ST_PACKET_DATA
	li r6, ST_PACKET_LENGTH
	lhbrx r5, r6, r31
	bl CopyMemory
	addi r3, r31, ST_PACKET
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	mtlr r30
	blr
.endfn cmdWriteRegisters

/* Command 2: reads from the saved registers. */
.fn cmdReadRegisters, global
	mflr r30
	li r6, ST_PACKET_ADDRESS
	lwbrx r4, r6, r31
	addi r5, r31, 0x0
	add r4, r4, r5
	addi r3, r31, ST_PACKET_DATA
	li r6, ST_PACKET_LENGTH
	lhbrx r5, r6, r31
	mr r29, r5
	bl CopyMemory
	addi r3, r31, ST_PACKET
	mr r4, r29
	addi r4, r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdReadRegisters

/* Command 3: writes to memory. The caches are flushed, because the bytes may be code. It is meant to leave
 * the locked cache alone while the game has it off, but it tests the packet's address, not the target's. */
.fn cmdRecvMem, global
	mflr r30
	li r6, ST_PACKET_ADDRESS
	lwbrx r3, r6, r31
	addi r4, r31, ST_PACKET_DATA
	li r6, ST_PACKET_LENGTH
	lhbrx r5, r6, r31
	/* 0xE0000000 to 0xE0003FFF is the locked cache. */
	lwz r7, ST_HID2(r31)
	andis. r7, r7, 0x1000
	bne .LcmdRecvMem_1
	lis r7, 0xe000
	cmplw r4, r7
	blt .LcmdRecvMem_1
	ori r7, r7, 0x3fff
	cmplw r4, r7
	bgt .LcmdRecvMem_1
	li r6, ST_PACKET_LENGTH
	li r4, 0x0
	sthbrx r4, r6, r31
	addi r3, r31, ST_PACKET
	li r4, 0x8
	b .LcmdRecvMem_3
.LcmdRecvMem_1:
	mr r28, r3
	mr r29, r5
	bl CopyMemory
	cmplwi r3, 0x1
	beq .LcmdRecvMem_2
.LcmdRecvMem_2:
	mr r3, r28
	mr r4, r29
	bl DCFlushRange
	mr r3, r28
	mr r4, r29
	bl ICInvalidateRange
	addi r3, r31, ST_PACKET
.LcmdRecvMem_3:
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	mtlr r30
	blr
.endfn cmdRecvMem

/* Command 4: reads from memory, at most 0x8000 bytes. Where there is no memory, and for the locked cache
 * while it is off, the answer has no such bytes: 0xAA for the first, no data for the second. */
.fn cmdSendMem, global
	mflr r30
	li r6, ST_PACKET_LENGTH
	lis r3, 0x0
	ori r3, r3, 0x8000
	lhbrx r5, r6, r31
	cmplw r5, r3
	ble .LcmdSendMem_1
	mr r5, r3
	stwbrx r5, r6, r31
.LcmdSendMem_1:
	mr r29, r5
	addi r3, r31, ST_PACKET_DATA
	li r6, ST_PACKET_ADDRESS
	lwbrx r4, r6, r31
	/* 0xE0000000 to 0xE0003FFF is the locked cache. */
	lwz r7, ST_HID2(r31)
	andis. r7, r7, 0x1000
	bne .LcmdSendMem_4
	lis r7, 0xe000
	cmplw r4, r7
	blt .LcmdSendMem_2
	ori r7, r7, 0x3fff
	cmplw r4, r7
	bgt .LcmdSendMem_2
	li r6, ST_PACKET_LENGTH
	li r4, 0x0
	sthbrx r4, r6, r31
	addi r3, r31, ST_PACKET
	li r4, 0x8
	b .LcmdSendMem_7
.LcmdSendMem_2:
	bl CopyMemory
	cmplwi r3, 0x1
	beq .LcmdSendMem_6
	/* There is no such memory: fill the answer. */
	addi r6, r31, ST_PACKET_DATA
	mr r3, r29
	li r5, 0xaa
.LcmdSendMem_3:
	subi r3, r3, 0x1
	stbx r5, r3, r6
	cmpwi r3, 0x0
	bgt .LcmdSendMem_3
	b .LcmdSendMem_6
.LcmdSendMem_4:
	/* The locked cache is on: read it, but don't flush it. */
	mr r28, r4
	bl CopyMemory
	lis r7, 0xe000
	cmplw r4, r7
	blt .LcmdSendMem_5
	ori r7, r7, 0x3fff
	cmplw r4, r7
	ble .LcmdSendMem_6
.LcmdSendMem_5:
	mr r3, r28
	mr r4, r29
	bl DCFlushRange
.LcmdSendMem_6:
	addi r3, r31, ST_PACKET
	mr r4, r29
	addi r4, r4, 0x8
.LcmdSendMem_7:
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdSendMem

/* Command 8: says whether the game runs, and whether the debugger started it. */
.fn cmdStatus, global
	mflr r30
	lwz r3, ST_RUNNING(r31)
	stw r3, ST_PACKET_DATA(r31)
	lwz r5, ST_BOOTED(r31)
	li r6, ST_PACKET_ADDRESS
	stwbrx r5, r6, r31
	li r4, 0x4
	li r6, ST_PACKET_LENGTH
	sthbrx r4, r6, r31
	addi r3, r31, ST_PACKET
	addi r4, r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdStatus

/* Command 11: lists the relocatable modules that are loaded, up to 64, four words each. */
.fn cmdModuleList, global
	mflr r30
	li r4, 0x0
	addi r5, r31, ST_PACKET_DATA+4
	lis r6, 0x8000
	lwz r6, 0x30c8(r6)
	cmpwi r6, 0x0
	beq .LcmdModuleList_2
	li r7, 0x0
	li r8, 0x4
	li r9, 0x8
	li r10, 0xc
.LcmdModuleList_1:
	addi r4, r4, 0x1
	stwbrx r6, r7, r5
	lwz r3, 0x0(r6)
	stwbrx r3, r8, r5
	lwz r3, 0x14(r6)
	stwbrx r3, r9, r5
	lwz r3, 0x18(r6)
	stwbrx r3, r10, r5
	addi r5, r5, 0x10
	cmpwi r4, 0x40
	beq .LcmdModuleList_2
	lwz r6, 0x4(r6)
	cmpwi r6, 0x0
	bne .LcmdModuleList_1
.LcmdModuleList_2:
	addi r3, r31, ST_PACKET_DATA
	li r6, 0x0
	stwbrx r4, r6, r3
	li r6, ST_PACKET_LENGTH
	subf r4, r3, r5
	stwbrx r4, r6, r31
	addi r4, r4, 0x8
	addi r3, r31, ST_PACKET
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdModuleList

/* Command 12: lists the threads, up to 64. Each has seven words of its own, then the number of threads
 * that wait for its end, the number of mutexes that it holds, and both lists. */
.fn cmdThreadList, global
	mflr r30
	li r4, 0x0
	addi r5, r31, ST_PACKET_DATA+4
	lis r6, 0x8000
	lwz r6, 0xdc(r6)
	cmpwi r6, 0x0
	beq .LcmdThreadList_6
	li r7, 0x0
	li r8, 0x4
	li r9, 0x8
	li r10, 0xc
	li r11, 0x10
	li r12, 0x14
	li r14, 0x18
	li r15, 0x1c
	li r16, 0x20
.LcmdThreadList_1:
	/* Address, state, suspend count, priority, base priority, exit value and the mutex it waits for. */
	addi r4, r4, 0x1
	stwbrx r6, r7, r5
	lwz r3, 0x2c8(r6)
	stwbrx r3, r8, r5
	lwz r3, 0x2cc(r6)
	stwbrx r3, r9, r5
	lwz r3, 0x2d0(r6)
	stwbrx r3, r10, r5
	lwz r3, 0x2d4(r6)
	stwbrx r3, r11, r5
	lwz r3, 0x2d8(r6)
	stwbrx r3, r12, r5
	lwz r3, 0x2f0(r6)
	stwbrx r3, r14, r5
	/* The threads that wait for its end. */
	li r18, 0x0
	lwz r3, 0x2e8(r6)
	addi r17, r5, 0x24
.LcmdThreadList_2:
	cmpwi r3, 0x0
	beq .LcmdThreadList_3
	stwbrx r3, r18, r17
	addi r18, r18, 0x4
	lwz r3, 0x2e0(r3)
	b .LcmdThreadList_2
.LcmdThreadList_3:
	add r17, r17, r18
	srwi r18, r18, 2
	stwbrx r18, r15, r5
	/* The mutexes that it holds. */
	li r18, 0x0
	lwz r3, 0x2f4(r6)
.LcmdThreadList_4:
	cmpwi r3, 0x0
	beq .LcmdThreadList_5
	stwbrx r3, r18, r17
	addi r18, r18, 0x4
	lwz r3, 0x10(r3)
	b .LcmdThreadList_4
.LcmdThreadList_5:
	add r17, r17, r18
	srwi r18, r18, 2
	stwbrx r18, r16, r5
	mr r5, r17
	cmpwi r4, 0x40
	beq .LcmdThreadList_6
	lwz r6, 0x2fc(r6)
	cmpwi r6, 0x0
	bne .LcmdThreadList_1
.LcmdThreadList_6:
	addi r3, r31, ST_PACKET_DATA
	li r6, 0x0
	stwbrx r4, r6, r3
	li r6, ST_PACKET_LENGTH
	subf r4, r3, r5
	sthbrx r4, r6, r31
	addi r4, r4, 0x8
	addi r3, r31, ST_PACKET
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdThreadList

/* Command 15: resets the console. */
.fn cmdReset, global
	lis r5, 0xcc00
	li r3, 0x4cc8
	li r4, 0x3
	stw r4, 0x3024(r5)
	stw r3, 0x3024(r5)
	nop
	b cmdReset
.endfn cmdReset

/* Command 16: the debugger went away. */
.fn cmdDisconnect, global
	lis r4, bConnected@h
	ori r4, r4, bConnected@l
	li r5, 0x0
	stw r5, 0x0(r4)
	blr
.endfn cmdDisconnect

/* Command 17: meant for the performance tuner. It only looks at the packet. */
.fn cmdTuner, global
	mflr r30
	lbz r3, ST_PACKET_ADDRESS+3(r31)
	lis r4, 0x0
	ori r4, r4, ST_PACKET_ADDRESS
	lhbrx r4, r4, r31
	lwz r5, ST_PACKET_DATA(r31)
	cmplwi r3, 0xff
	beq tunerprotocol
.sym tunerprotocol, global
	mtlr r30
	blr
.endfn cmdTuner

/* Says in the flags whether the disc drive has a finished command or an error waiting. */
.fn DiscPending, global
	lis r3, 0xcc00
	ori r3, r3, 0x6000
	lwz r4, 0x0(r3)
	andi. r4, r4, 0x14
	li r4, 0x0
	blr
.endfn DiscPending

/* Waits until the disc drive has finished, and clears its flags. r3 is the drive's first register. */
.fn WaitForDisc, global
	lwz r4, 0x0(r3)
	andi. r4, r4, 0x14
	beq WaitForDisc
	stw r4, 0x0(r3)
	blr
.endfn WaitForDisc

/* Command 18: says what console this is: the flags with which the disc drive answered, the size of the memory,
 * the kind of console and the drive's description of itself, 0x20 bytes. The drive isn't asked, and its flags
 * are 0, while an earlier command's end or error waits for the game. */
.fn cmdConsoleInfo, global
	mflr r30
	bl DiscPending
	bne .LcmdConsoleInfo_1
	/* Ask the drive for its description: 0x12 is the drive's command for that. */
	lis r3, DriveDescription@h
	ori r3, r3, DriveDescription@l
	li r4, 0x20
	bl DCInvalidateRange
	lis r3, 0xcc00
	ori r3, r3, 0x6000
	li r4, 0x14
	stw r4, 0x0(r3)
	lis r4, 0x1200
	stw r4, 0x8(r3)
	li r4, 0x0
	stw r4, 0xc(r3)
	stw r4, 0x10(r3)
	lis r4, DriveDescription@h
	ori r4, r4, DriveDescription@l
	stw r4, 0x14(r3)
	li r4, 0x20
	stw r4, 0x18(r3)
	li r4, 0x3
	stw r4, 0x1c(r3)
	bl WaitForDisc
.LcmdConsoleInfo_1:
	addi r3, r31, ST_PACKET_DATA
	stw r4, 0x0(r3)
	lis r4, 0x8000
	ori r4, r4, 0x24
	lwzu r5, 0x4(r4)
	stwu r5, 0x4(r3)
	lwzu r5, 0x4(r4)
	stwu r5, 0x4(r3)
	addi r3, r3, 0x4
	lis r4, DriveDescription@h
	ori r4, r4, DriveDescription@l
	li r5, 0x20
	bl CopyMemory
	li r4, 0x2c
	li r5, ST_PACKET_LENGTH
	sthbrx r4, r5, r31
	addi r3, r31, ST_PACKET
	addi r4, r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdConsoleInfo

/* Command 19: controls the fake disc drive. The top bit of the answer turns the watchpoint off. */
.fn cmdDVDEmu, global
	mflr r30
	lbz r3, ST_PACKET_PARAMETER(r31)
	bl SNDVDEmuControl
	sth r3, ST_PACKET_DATA(r31)
	clrrwi. r3, r3, 31
	beq .LcmdDVDEmu_1
	/* Keep the watchpoint for when the game goes on. */
	mfspr r4, DABR
	stw r4, ST_DABR(r31)
	li r3, 0x0
	mtspr DABR, r3
.LcmdDVDEmu_1:
	li r4, 0x2
	li r5, ST_PACKET_LENGTH
	sthbrx r4, r5, r31
	addi r3, r31, ST_PACKET
	addi r4, r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	bne CommsError
	mtlr r30
	blr
.endfn cmdDVDEmu

/* Command 14: starts a program that was just loaded. Interrupts and the picture are turned off, and
 * cmdGo follows. */
.fn cmdStartProgram, global
	li r6, ST_PACKET_ADDRESS
	lwbrx r3, r6, r31
	stw r3, ST_SRR0(r31)
	/* No interrupts. */
	mfmsr r3
	rlwinm r3, r3, 0, 17, 15
	mtmsr r3
	lis r5, 0xcc00
	li r4, 0x0
	stw r4, 0x3004(r5)
	li r4, 0x0
	/* The picture off. */
	lis r3, 0xcc00
	sth r4, 0x2002(r3)
.endfn cmdStartProgram

/* Command 5, and the end of every stop: puts all registers back and lets the game go on. */
.fn cmdGo, global
	lwz r4, ST_LINK(r31)
	cmpwi r4, 0x3
	bne .LcmdGo_1
	/* Clear the debugger interface's interrupt. */
	lis r5, 0xcc00
	li r4, 0x1000
	stw r4, 0x3000(r5)
.LcmdGo_1:
	li r5, 0x0
	stw r5, ST_RUNNING(r31)
	bl RestoreSystemRegisters
	bl RestoreFloatRegisters
	lwz r5, ST_CR(r31)
	mtcrf 255, r5
	lwz r5, ST_LR(r31)
	mtlr r5
	/* The memory protection of the game. */
	lwz r5, ST_PROTECTION(r31)
	lis r4, 0xcc00
	sth r5, 0x4010(r4)
	lis r5, bInStub@h
	ori r5, r5, bInStub@l
	li r4, 0x0
	stw r4, 0x0(r5)
	lwz r30, ST_GPR+8*30(r31)
	lwz r29, ST_GPR+8*29(r31)
	lwz r28, ST_GPR+8*28(r31)
	lwz r27, ST_GPR+8*27(r31)
	lwz r26, ST_GPR+8*26(r31)
	lwz r25, ST_GPR+8*25(r31)
	lwz r24, ST_GPR+8*24(r31)
	lwz r23, ST_GPR+8*23(r31)
	lwz r22, ST_GPR+8*22(r31)
	lwz r21, ST_GPR+8*21(r31)
	lwz r20, ST_GPR+8*20(r31)
	lwz r19, ST_GPR+8*19(r31)
	lwz r18, ST_GPR+8*18(r31)
	lwz r17, ST_GPR+8*17(r31)
	lwz r16, ST_GPR+8*16(r31)
	lwz r15, ST_GPR+8*15(r31)
	lwz r14, ST_GPR+8*14(r31)
	lwz r13, ST_GPR+8*13(r31)
	lwz r12, ST_GPR+8*12(r31)
	lwz r11, ST_GPR+8*11(r31)
	lwz r10, ST_GPR+8*10(r31)
	lwz r9, ST_GPR+8*9(r31)
	lwz r8, ST_GPR+8*8(r31)
	lwz r7, ST_GPR+8*7(r31)
	lwz r6, ST_GPR+8*6(r31)
	lwz r5, ST_GPR+8*5(r31)
	lwz r4, ST_GPR+8*4(r31)
	lwz r2, ST_GPR+8*2(r31)
	lwz r3, ST_GPR+8*3(r31)
	lwz r1, ST_GPR+8*1(r31)
	lwz r0, ST_GPR+8*0(r31)
	lwz r31, ST_GPR+8*31(r31)
	rfi
.endfn cmdGo

/* The game printed a text: r3 the characters, r4 the count. Single characters are collected until there are
 * sixteen or a line ends. */
.fn WriteTTY, global
	lwz r5, ST_GPR+8*4(r31)
	cmpwi r5, 0x0
	beq .LWriteTTY_3
	lis r3, SN_BUFFERED_TTY@h
	ori r3, r3, SN_BUFFERED_TTY@l
	lwz r3, 0x0(r3)
	cmpwi r3, 0x0
	beq .LWriteTTY_1
	cmpwi r5, 0x1
	bne .LWriteTTY_1
	lwz r3, ST_GPR+8*3(r31)
	lbz r3, 0x0(r3)
	cmpwi r3, 0xa
	beq .LWriteTTY_1
	cmpwi r3, 0xd
	beq .LWriteTTY_1
	lbz r5, ST_TEXT_LENGTH(r31)
	add r4, r5, r31
	stb r3, ST_TEXT(r4)
	addi r5, r5, 0x1
	stb r5, ST_TEXT_LENGTH(r31)
	cmpwi r5, 0x10
	bne .LWriteTTY_3
	addi r4, r31, ST_TEXT
	bl SendText
	li r5, 0x0
	stb r5, ST_TEXT_LENGTH(r31)
	b .LWriteTTY_3
.LWriteTTY_1:
	lbz r5, ST_TEXT_LENGTH(r31)
	cmpwi r5, 0x0
	beq .LWriteTTY_2
	addi r4, r31, ST_TEXT
	bl SendText
	li r5, 0x0
	stb r5, ST_TEXT_LENGTH(r31)
.LWriteTTY_2:
	lwz r4, ST_GPR+8*3(r31)
	lwz r5, ST_GPR+8*4(r31)
	bl SendText
.LWriteTTY_3:
	lwz r3, ST_SRR0(r31)
	addi r3, r3, 0x4
	stw r3, ST_SRR0(r31)
	li r3, 0x0
	stw r3, ST_GPR+8*3(r31)
	b cmdGo
.endfn WriteTTY

/* The game asked for the collected characters to be sent. */
.fn FlushTTY, global
	lbz r5, ST_TEXT_LENGTH(r31)
	cmpwi r5, 0x0
	beq .LFlushTTY_1
	addi r4, r31, ST_TEXT
	bl SendText
	li r5, 0x0
	stb r5, ST_TEXT_LENGTH(r31)
.LFlushTTY_1:
	lwz r3, ST_SRR0(r31)
	addi r3, r3, 0x4
	stw r3, ST_SRR0(r31)
	b cmdGo
.endfn FlushTTY

/* Sends the text at r3 to the debugger's window. The second entry takes the characters in r4 and the
 * count in r5. */
.fn proviewtty, global
	mr r5, r3
	lbz r0, 0x0(r5)
	cmpwi r0, 0x0
	beq .Lproviewtty_2
.Lproviewtty_1:
	lbzu r0, 0x1(r5)
	cmpwi r0, 0x0
	bne .Lproviewtty_1
.Lproviewtty_2:
	subf r5, r3, r5
	mr r4, r3
.sym SendText, global
	addi r3, r31, ST_PACKET_DATA
	mr r28, r5
	mflr r29
	bl CopyMemory
	mr r4, r28
	addi r3, r31, ST_PACKET
	li r6, 0xd
	stb r6, 0x0(r3)
	li r6, 0x2
	sthbrx r4, r6, r3
	addi r4, r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	mtlr r29
	blr
.endfn proviewtty

/* Puts back the registers that control the processor. */
.fn RestoreSystemRegisters, global
	lwz r5, ST_HID2(r31)
	mtspr HID2, r5
	lwz r5, ST_HID1(r31)
	mtspr HID1, r5
	lwz r5, ST_HID0(r31)
	mtspr HID0, r5
	lwz r5, ST_DABR(r31)
	mtspr DABR, r5
	lwz r5, ST_CTR(r31)
	mtctr r5
	lwz r5, ST_XER(r31)
	mtxer r5
	lwz r5, ST_SRR0(r31)
	mtsrr0 r5
	lwz r5, ST_SRR1(r31)
	mtsrr1 r5
	blr
.endfn RestoreSystemRegisters

/* Puts back the float registers. If they belonged to another thread than the one that runs, the kept values go
 * to the context of the one that runs, and the other thread's come back to the registers. */
.fn RestoreFloatRegisters, global
	mfmsr r5
	ori r5, r5, 0x900
	xori r5, r5, 0x900
	ori r5, r5, 0x2000
	mtmsr r5
	isync
	lfd f0, ST_FPSCR(r31)
	mtfsf 255, f0
	mfspr r5, HID2
	isync
	extrwi. r5, r5, 1, 2
	beq .LRestoreFloatRegisters_1
	li r5, 0x0
	mtspr GQR0, r5
	isync
	psq_l f0, ST_PS+8*0(r31), 0, qr0
	psq_l f1, ST_PS+8*1(r31), 0, qr0
	psq_l f2, ST_PS+8*2(r31), 0, qr0
	psq_l f3, ST_PS+8*3(r31), 0, qr0
	psq_l f4, ST_PS+8*4(r31), 0, qr0
	psq_l f5, ST_PS+8*5(r31), 0, qr0
	psq_l f6, ST_PS+8*6(r31), 0, qr0
	psq_l f7, ST_PS+8*7(r31), 0, qr0
	psq_l f8, ST_PS+8*8(r31), 0, qr0
	psq_l f9, ST_PS+8*9(r31), 0, qr0
	psq_l f10, ST_PS+8*10(r31), 0, qr0
	psq_l f11, ST_PS+8*11(r31), 0, qr0
	psq_l f12, ST_PS+8*12(r31), 0, qr0
	psq_l f13, ST_PS+8*13(r31), 0, qr0
	psq_l f14, ST_PS+8*14(r31), 0, qr0
	psq_l f15, ST_PS+8*15(r31), 0, qr0
	psq_l f16, ST_PS+8*16(r31), 0, qr0
	psq_l f17, ST_PS+8*17(r31), 0, qr0
	psq_l f18, ST_PS+8*18(r31), 0, qr0
	psq_l f19, ST_PS+8*19(r31), 0, qr0
	psq_l f20, ST_PS+8*20(r31), 0, qr0
	psq_l f21, ST_PS+8*21(r31), 0, qr0
	psq_l f22, ST_PS+8*22(r31), 0, qr0
	psq_l f23, ST_PS+8*23(r31), 0, qr0
	psq_l f24, ST_PS+8*24(r31), 0, qr0
	psq_l f25, ST_PS+8*25(r31), 0, qr0
	psq_l f26, ST_PS+8*26(r31), 0, qr0
	psq_l f27, ST_PS+8*27(r31), 0, qr0
	psq_l f28, ST_PS+8*28(r31), 0, qr0
	psq_l f29, ST_PS+8*29(r31), 0, qr0
	psq_l f30, ST_PS+8*30(r31), 0, qr0
	psq_l f31, ST_PS+8*31(r31), 0, qr0
	lwz r5, ST_GQR+8*0(r31)
	mtspr GQR0, r5
	lwz r5, ST_GQR+8*1(r31)
	mtspr GQR1, r5
	lwz r5, ST_GQR+8*2(r31)
	mtspr GQR2, r5
	lwz r5, ST_GQR+8*3(r31)
	mtspr GQR3, r5
	lwz r5, ST_GQR+8*4(r31)
	mtspr GQR4, r5
	lwz r5, ST_GQR+8*5(r31)
	mtspr GQR5, r5
	lwz r5, ST_GQR+8*6(r31)
	mtspr GQR6, r5
	lwz r5, ST_GQR+8*7(r31)
	mtspr GQR7, r5
.LRestoreFloatRegisters_1:
	lfd f0, ST_FPR+8*0(r31)
	lfd f1, ST_FPR+8*1(r31)
	lfd f2, ST_FPR+8*2(r31)
	lfd f3, ST_FPR+8*3(r31)
	lfd f4, ST_FPR+8*4(r31)
	lfd f5, ST_FPR+8*5(r31)
	lfd f6, ST_FPR+8*6(r31)
	lfd f7, ST_FPR+8*7(r31)
	lfd f8, ST_FPR+8*8(r31)
	lfd f9, ST_FPR+8*9(r31)
	lfd f10, ST_FPR+8*10(r31)
	lfd f11, ST_FPR+8*11(r31)
	lfd f12, ST_FPR+8*12(r31)
	lfd f13, ST_FPR+8*13(r31)
	lfd f14, ST_FPR+8*14(r31)
	lfd f15, ST_FPR+8*15(r31)
	lfd f16, ST_FPR+8*16(r31)
	lfd f17, ST_FPR+8*17(r31)
	lfd f18, ST_FPR+8*18(r31)
	lfd f19, ST_FPR+8*19(r31)
	lfd f20, ST_FPR+8*20(r31)
	lfd f21, ST_FPR+8*21(r31)
	lfd f22, ST_FPR+8*22(r31)
	lfd f23, ST_FPR+8*23(r31)
	lfd f24, ST_FPR+8*24(r31)
	lfd f25, ST_FPR+8*25(r31)
	lfd f26, ST_FPR+8*26(r31)
	lfd f27, ST_FPR+8*27(r31)
	lfd f28, ST_FPR+8*28(r31)
	lfd f29, ST_FPR+8*29(r31)
	lfd f30, ST_FPR+8*30(r31)
	lfd f31, ST_FPR+8*31(r31)
	/* The thread that runs, and the one whose floats the registers held. */
	lis r5, 0x8000
	lwz r3, 0xd4(r5)
	lwz r30, 0xd8(r5)
	cmpw r3, r30
	beq .LRestoreFloatRegisters_3
	mflr r29
	bl SaveThreadFloats
	cmpwi r30, 0x0
	beq .LRestoreFloatRegisters_2
	mr r3, r30
	lhz r30, CTX_STATE(r3)
	ori r4, r30, 0x1
	sth r4, CTX_STATE(r3)
	bl LoadThreadFloats
	sth r30, CTX_STATE(r3)
.LRestoreFloatRegisters_2:
	mtlr r29
.LRestoreFloatRegisters_3:
	blr
.endfn RestoreFloatRegisters

/* Keeps the float registers of the thread that runs. They may have to be brought in first, because the SDK
 * only exchanges them between threads when a thread uses one. */
.fn SaveFloatRegisters, global
	mfmsr r5
	ori r5, r5, 0x900
	xori r5, r5, 0x900
	ori r5, r5, 0x2000
	mtmsr r5
	isync
	/* The thread that runs, and the one whose floats the registers hold. */
	lis r5, 0x8000
	lwz r30, 0xd4(r5)
	lwz r3, 0xd8(r5)
	cmpw r3, r30
	beq .LSaveFloatRegisters_2
	mflr r29
	cmpwi r3, 0x0
	beq .LSaveFloatRegisters_1
	bl SaveThreadFloats
.LSaveFloatRegisters_1:
	mr r3, r30
	lhz r30, CTX_STATE(r3)
	ori r4, r30, 0x1
	sth r4, CTX_STATE(r3)
	bl LoadThreadFloats
	sth r30, CTX_STATE(r3)
	mtlr r29
.LSaveFloatRegisters_2:
	stfd f0, ST_FPR+8*0(r31)
	stfd f1, ST_FPR+8*1(r31)
	stfd f2, ST_FPR+8*2(r31)
	stfd f3, ST_FPR+8*3(r31)
	stfd f4, ST_FPR+8*4(r31)
	stfd f5, ST_FPR+8*5(r31)
	stfd f6, ST_FPR+8*6(r31)
	stfd f7, ST_FPR+8*7(r31)
	stfd f8, ST_FPR+8*8(r31)
	stfd f9, ST_FPR+8*9(r31)
	stfd f10, ST_FPR+8*10(r31)
	stfd f11, ST_FPR+8*11(r31)
	stfd f12, ST_FPR+8*12(r31)
	stfd f13, ST_FPR+8*13(r31)
	stfd f14, ST_FPR+8*14(r31)
	stfd f15, ST_FPR+8*15(r31)
	stfd f16, ST_FPR+8*16(r31)
	stfd f17, ST_FPR+8*17(r31)
	stfd f18, ST_FPR+8*18(r31)
	stfd f19, ST_FPR+8*19(r31)
	stfd f20, ST_FPR+8*20(r31)
	stfd f21, ST_FPR+8*21(r31)
	stfd f22, ST_FPR+8*22(r31)
	stfd f23, ST_FPR+8*23(r31)
	stfd f24, ST_FPR+8*24(r31)
	stfd f25, ST_FPR+8*25(r31)
	stfd f26, ST_FPR+8*26(r31)
	stfd f27, ST_FPR+8*27(r31)
	stfd f28, ST_FPR+8*28(r31)
	stfd f29, ST_FPR+8*29(r31)
	stfd f30, ST_FPR+8*30(r31)
	stfd f31, ST_FPR+8*31(r31)
	mfspr r5, HID2
	isync
	extrwi. r5, r5, 1, 2
	beq .LSaveFloatRegisters_3
	mfspr r5, GQR0
	stw r5, ST_GQR+8*0(r31)
	mfspr r5, GQR1
	stw r5, ST_GQR+8*1(r31)
	mfspr r5, GQR2
	stw r5, ST_GQR+8*2(r31)
	mfspr r5, GQR3
	stw r5, ST_GQR+8*3(r31)
	mfspr r5, GQR4
	stw r5, ST_GQR+8*4(r31)
	mfspr r5, GQR5
	stw r5, ST_GQR+8*5(r31)
	mfspr r5, GQR6
	stw r5, ST_GQR+8*6(r31)
	mfspr r5, GQR7
	stw r5, ST_GQR+8*7(r31)
	li r5, 0x0
	mtspr GQR0, r5
	isync
	psq_st f0, ST_PS+8*0(r31), 0, qr0
	psq_st f1, ST_PS+8*1(r31), 0, qr0
	psq_st f2, ST_PS+8*2(r31), 0, qr0
	psq_st f3, ST_PS+8*3(r31), 0, qr0
	psq_st f4, ST_PS+8*4(r31), 0, qr0
	psq_st f5, ST_PS+8*5(r31), 0, qr0
	psq_st f6, ST_PS+8*6(r31), 0, qr0
	psq_st f7, ST_PS+8*7(r31), 0, qr0
	psq_st f8, ST_PS+8*8(r31), 0, qr0
	psq_st f9, ST_PS+8*9(r31), 0, qr0
	psq_st f10, ST_PS+8*10(r31), 0, qr0
	psq_st f11, ST_PS+8*11(r31), 0, qr0
	psq_st f12, ST_PS+8*12(r31), 0, qr0
	psq_st f13, ST_PS+8*13(r31), 0, qr0
	psq_st f14, ST_PS+8*14(r31), 0, qr0
	psq_st f15, ST_PS+8*15(r31), 0, qr0
	psq_st f16, ST_PS+8*16(r31), 0, qr0
	psq_st f17, ST_PS+8*17(r31), 0, qr0
	psq_st f18, ST_PS+8*18(r31), 0, qr0
	psq_st f19, ST_PS+8*19(r31), 0, qr0
	psq_st f20, ST_PS+8*20(r31), 0, qr0
	psq_st f21, ST_PS+8*21(r31), 0, qr0
	psq_st f22, ST_PS+8*22(r31), 0, qr0
	psq_st f23, ST_PS+8*23(r31), 0, qr0
	psq_st f24, ST_PS+8*24(r31), 0, qr0
	psq_st f25, ST_PS+8*25(r31), 0, qr0
	psq_st f26, ST_PS+8*26(r31), 0, qr0
	psq_st f27, ST_PS+8*27(r31), 0, qr0
	psq_st f28, ST_PS+8*28(r31), 0, qr0
	psq_st f29, ST_PS+8*29(r31), 0, qr0
	psq_st f30, ST_PS+8*30(r31), 0, qr0
	psq_st f31, ST_PS+8*31(r31), 0, qr0
.LSaveFloatRegisters_3:
	mffs f0
	stfd f0, ST_FPSCR(r31)
	blr
.endfn SaveFloatRegisters

/* Keeps the registers that control the processor, for the debugger to show. */
.fn SaveSystemRegisters, global
	mfxer r5
	stw r5, ST_XER(r31)
	mfctr r5
	stw r5, ST_CTR(r31)
	mfspr r5, HID0
	stw r5, ST_HID0(r31)
	mfspr r5, HID1
	stw r5, ST_HID1(r31)
	mfibatu r5, 0
	stw r5, ST_IBAT0U(r31)
	mfibatl r5, 0
	stw r5, ST_IBAT0L(r31)
	mfibatu r5, 1
	stw r5, ST_IBAT1U(r31)
	mfibatl r5, 1
	stw r5, ST_IBAT1L(r31)
	mfibatu r5, 2
	stw r5, ST_IBAT2U(r31)
	mfibatl r5, 2
	stw r5, ST_IBAT2L(r31)
	mfibatu r5, 3
	stw r5, ST_IBAT3U(r31)
	mfibatl r5, 3
	stw r5, ST_IBAT3L(r31)
	mfdbatu r5, 0
	stw r5, ST_DBAT0U(r31)
	mfdbatl r5, 0
	stw r5, ST_DBAT0L(r31)
	mfdbatu r5, 1
	stw r5, ST_DBAT1U(r31)
	mfdbatl r5, 1
	stw r5, ST_DBAT1L(r31)
	mfdbatu r5, 2
	stw r5, ST_DBAT2U(r31)
	mfdbatl r5, 2
	stw r5, ST_DBAT2L(r31)
	mfdbatu r5, 3
	stw r5, ST_DBAT3U(r31)
	mfdbatl r5, 3
	stw r5, ST_DBAT3L(r31)
	mfsr r5, 0
	stw r5, ST_SR+8*0(r31)
	mfsr r5, 1
	stw r5, ST_SR+8*1(r31)
	mfsr r5, 2
	stw r5, ST_SR+8*2(r31)
	mfsr r5, 3
	stw r5, ST_SR+8*3(r31)
	mfsr r5, 4
	stw r5, ST_SR+8*4(r31)
	mfsr r5, 5
	stw r5, ST_SR+8*5(r31)
	mfsr r5, 6
	stw r5, ST_SR+8*6(r31)
	mfsr r5, 7
	stw r5, ST_SR+8*7(r31)
	mfsr r5, 8
	stw r5, ST_SR+8*8(r31)
	mfsr r5, 9
	stw r5, ST_SR+8*9(r31)
	mfsr r5, 10
	stw r5, ST_SR+8*10(r31)
	mfsr r5, 11
	stw r5, ST_SR+8*11(r31)
	mfsr r5, 12
	stw r5, ST_SR+8*12(r31)
	mfsr r5, 13
	stw r5, ST_SR+8*13(r31)
	mfsr r5, 14
	stw r5, ST_SR+8*14(r31)
	mfsr r5, 15
	stw r5, ST_SR+8*15(r31)
	mfsprg r5, 0
	stw r5, ST_SPRG0(r31)
	mfsprg r5, 1
	stw r5, ST_SPRG1(r31)
	mfsprg r5, 2
	stw r5, ST_SPRG2(r31)
	mfsprg r5, 3
	stw r5, ST_SPRG3(r31)
	mfdar r5
	stw r5, ST_DAR(r31)
	mfdsisr r5
	stw r5, ST_DSISR(r31)
	mfear r5
	stw r5, ST_EAR(r31)
	mfspr r5, DABR
	stw r5, ST_DABR(r31)
	mfspr r5, TBL
	stw r5, ST_TBL(r31)
	mfspr r5, TBU
	stw r5, ST_TBU(r31)
	mfspr r5, L2CR
	stw r5, ST_L2CR(r31)
	mfdec r5
	stw r5, ST_DEC(r31)
	mfspr r5, IABR
	stw r5, ST_IABR(r31)
	mfspr r5, PMC1
	stw r5, ST_PMC1(r31)
	mfspr r5, PMC2
	stw r5, ST_PMC2(r31)
	mfspr r5, PMC3
	stw r5, ST_PMC3(r31)
	mfspr r5, PMC4
	stw r5, ST_PMC4(r31)
	mfspr r5, SIA
	stw r5, ST_SIA(r31)
	mfspr r5, MMCR0
	stw r5, ST_MMCR0(r31)
	mfspr r5, MMCR1
	stw r5, ST_MMCR1(r31)
	mfspr r5, THRM1
	stw r5, ST_THRM1(r31)
	mfspr r5, THRM2
	stw r5, ST_THRM2(r31)
	mfspr r5, THRM3
	stw r5, ST_THRM3(r31)
	mfspr r5, ICTC
	stw r5, ST_ICTC(r31)
	mfsdr1 r5
	stw r5, ST_SDR1(r31)
	mfspr r5, PVR
	stw r5, ST_PVR(r31)
	mfspr r5, DMA_L
	stw r5, ST_DMA_L(r31)
	mfspr r5, DMA_U
	stw r5, ST_DMA_U(r31)
	mfspr r5, WPAR
	stw r5, ST_WPAR(r31)
	mfspr r5, HID2
	stw r5, ST_HID2(r31)
	blr
.endfn SaveSystemRegisters

/* Copied over the console's exception vectors. Leaves r31, the place, the machine state, the link register
 * and the number of the vector in low memory, turns address translation on and goes on below. It has room
 * for 21 instructions. */
.fn VectorCode, global
	stw r31, LOW_R31(r0)
	mfsrr0 r31
	stw r31, LOW_SRR0(r0)
	mfsrr1 r31
	stw r31, LOW_SRR1(r0)
	mfmsr r31
	ori r31, r31, 0x30
	mtsrr1 r31
	lis r31, EnterFromVector@h
	ori r31, r31, EnterFromVector@l
	mtsrr0 r31
	mflr r31
	stw r31, LOW_LR(r0)
	bl .LVectorCode_1
.LVectorCode_1:
	mflr r31
	stw r31, LOW_VECTOR(r0)
	rfi
	.space 0x10
.endfn VectorCode

/* Copied over the vector for program errors, which the stub shares with the game: a float error goes to
 * the game's own handler, unless SN_FPE says otherwise. InstallVectors corrects the branch. */
.fn ProgramVectorCode, global
	stw r31, LOW_R31(r0)
	mfsrr0 r31
	stw r31, LOW_SRR0(r0)
	mfcr r31
	mtsprg 0, r31
	mfxer r31
	mtsprg 1, r31
	mfsrr1 r31
	stw r31, LOW_SRR1(r0)
	/* Bit 11 of the machine state: a float error. */
	extrwi r31, r31, 6, 10
	cmpwi r31, 0x10
	bne .LProgramVectorCode_1
	lis r31, SN_FPE@h
	ori r31, r31, SN_FPE@l
	clrlwi r31, r31, 4
	lwz r31, 0(r31)
	cmpwi r31, 0x0
	bne .LProgramVectorCode_1
	mfsprg r31, 0
	mtcrf 255, r31
	mfsprg r31, 1
	mtxer r31
	lwz r31, LOW_R31(r0)
	b NOA_ProgramExc
.LProgramVectorCode_1:
	mfsprg r31, 0
	mtcrf 255, r31
	mfsprg r31, 1
	mtxer r31
	mfmsr r31
	ori r31, r31, 0x30
	mtsrr1 r31
	lis r31, EnterFromVector@h
	ori r31, r31, EnterFromVector@l
	mtsrr0 r31
	mflr r31
	stw r31, LOW_LR(r0)
	bl .LProgramVectorCode_2
.LProgramVectorCode_2:
	mflr r31
	stw r31, LOW_VECTOR(r0)
	rfi
	.space 0x10
.endfn ProgramVectorCode

/* Keeps the registers after either vector, and goes on into HandleException. */
.fn EnterFromVector, global
	lis r31, StubState@h
	ori r31, r31, StubState@l
	stw r0, ST_GPR+8*0(r31)
	stw r1, ST_GPR+8*1(r31)
	stw r2, ST_GPR+8*2(r31)
	stw r3, ST_GPR+8*3(r31)
	stw r4, ST_GPR+8*4(r31)
	stw r5, ST_GPR+8*5(r31)
	stw r6, ST_GPR+8*6(r31)
	stw r7, ST_GPR+8*7(r31)
	stw r8, ST_GPR+8*8(r31)
	stw r9, ST_GPR+8*9(r31)
	stw r10, ST_GPR+8*10(r31)
	stw r11, ST_GPR+8*11(r31)
	stw r12, ST_GPR+8*12(r31)
	stw r13, ST_GPR+8*13(r31)
	stw r14, ST_GPR+8*14(r31)
	stw r15, ST_GPR+8*15(r31)
	stw r16, ST_GPR+8*16(r31)
	stw r17, ST_GPR+8*17(r31)
	stw r18, ST_GPR+8*18(r31)
	stw r19, ST_GPR+8*19(r31)
	stw r20, ST_GPR+8*20(r31)
	stw r21, ST_GPR+8*21(r31)
	stw r22, ST_GPR+8*22(r31)
	stw r23, ST_GPR+8*23(r31)
	stw r24, ST_GPR+8*24(r31)
	stw r25, ST_GPR+8*25(r31)
	stw r26, ST_GPR+8*26(r31)
	stw r27, ST_GPR+8*27(r31)
	stw r28, ST_GPR+8*28(r31)
	stw r29, ST_GPR+8*29(r31)
	stw r30, ST_GPR+8*30(r31)
	lis r1, StubStackTop@h
	ori r1, r1, StubStackTop@l
	mfcr r5
	stw r5, ST_CR(r31)
	mfmsr r5
	stw r5, ST_MSR(r31)
	bl SaveSystemRegisters
	bl SaveFloatRegisters
	/* The vector's notes are at real addresses: turn data translation off for a moment. */
	mfmsr r9
	xori r0, r9, 0x10
	mtmsr r0
	sync
	lwz r4, LOW_R31(r0)
	lwz r5, LOW_LR(r0)
	lwz r6, LOW_SRR0(r0)
	lwz r7, LOW_SRR1(r0)
	lwz r8, LOW_VECTOR(r0)
	srwi r8, r8, 8
	mtmsr r9
	sync
.endfn EnterFromVector

/* Every exception ends up here: r4 is the game's r31, r5 its link register, r6 the place, r7 the machine
 * state and r8 the number of the exception. Some are requests of the game, which uses invalid instructions
 * to call the stub: 1 pause, 2 let the debugger in, 3 and 4 text, 0x10 and up the file server. */
.fn HandleException, global
	lis r2, _SDA2_BASE_@h
	ori r2, r2, _SDA2_BASE_@l
	lis r13, _SDA_BASE_@h
	ori r13, r13, _SDA_BASE_@l
	/* Keep what is left. The single-step bits are not the game's. */
	stw r4, ST_GPR+8*31(r31)
	stw r5, ST_LR(r31)
	stw r6, ST_SRR0(r31)
	ori r7, r7, 0x600
	xori r7, r7, 0x600
	stw r7, ST_SRR1(r31)
	stw r8, ST_EXCEPTION(r31)
	/* Let the stub touch all memory, and turn the watchpoint off. */
	lis r4, 0xcc00
	lhz r5, 0x4010(r4)
	stw r5, ST_PROTECTION(r31)
	li r5, 0xff
	sth r5, 0x4010(r4)
	li r4, 0x0
	mtspr DABR, r4
	/* A single step? */
	cmpwi r8, 0xd
	bne .LHandleException_2
	/* It stepped over a watchpoint that was not meant: put it back and go on. */
	lwz r4, ST_SKIPPING(r31)
	cmpwi r4, 0x0
	beq .LHandleException_1
	li r4, 0x0
	stw r4, ST_SKIPPING(r31)
	lwz r4, ST_SKIPPED_DABR(r31)
	stw r4, ST_DABR(r31)
	b cmdGo
.LHandleException_1:
	/* It followed DBcallback: take the single-step bit out of the register it was copied to. */
	lwz r4, ST_STEP_ADDRESS(r31)
	cmpwi r4, 0x0
	beq .Lstopped
	lwz r4, ST_STEP_REGISTER(r31)
	add r5, r31, r4
	lwz r7, 0x0(r5)
	ori r7, r7, 0x600
	xori r7, r7, 0x600
	stw r7, 0x0(r5)
	li r4, 0x0
	stw r4, ST_STEP_ADDRESS(r31)
	b .Lstopped
.LHandleException_2:
	bl CompleteAsync
	lwz r8, ST_EXCEPTION(r31)
	/* An invalid instruction? */
	cmpwi r8, 0x7
	bne .LHandleException_8
	lwz r4, ST_SRR0(r31)
	lwz r3, 0x0(r4)
	cmpwi r3, 0x5f
	bgt checkexternal
	cmpwi r3, 0x50
	bge checkexternal
	/* 1: pause. */
	cmpwi r3, 0x1
	bne .LHandleException_5
	li r5, 0x1e
	stw r5, ST_EXCEPTION(r31)
	addi r4, r4, 0x4
	stw r4, ST_SRR0(r31)
	lis r3, PauseText@h
	ori r3, r3, PauseText@l
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LHandleException_3
	bl OSReport
	b .LHandleException_4
.LHandleException_3:
	bl proviewtty
.LHandleException_4:
	b checkexternal
.LHandleException_5:
	/* 4: send the collected text. 3: text. */
	cmpwi r3, 0x4
	beq FlushTTY
	cmpwi r3, 0x3
	beq WriteTTY
	/* 2: let the debugger in, if it has sent something. */
	cmpwi r3, 0x2
	bne .LHandleException_6
	addi r4, r4, 0x4
	stw r4, ST_SRR0(r31)
	lwz r0, ST_COMMS_QUERY(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq cmdGo
	li r4, 0x1
	stw r4, ST_RUNNING(r31)
	b .Lstopped
.LHandleException_6:
	/* 0x10 and up: the file server. */
	cmpwi r3, 0x10
	blt checkexternal
	cmpwi r3, 0x16
	ble .LHandleException_7
	lwz r4, ST_LINK(r31)
	cmpwi r4, 0x4
	bne checkexternal
	cmpwi r3, 0x1b
	bgt checkexternal
.LHandleException_7:
	andi. r3, r3, 0xf
	b snFileserver
.LHandleException_8:
	/* A watchpoint? */
	cmpwi r8, 0x3
	bne checkexternal
	lwz r5, ST_DSISR(r31)
	extrwi. r5, r5, 1, 9
	beq checkexternal
	bl IsOtherBytes
	cmpwi r3, 0x0
	beq .LHandleException_9
	/* The game touched bytes next to the watched ones. Step over the instruction and go on. */
	lwz r3, ST_SRR1(r31)
	ori r3, r3, 0x400
	stw r3, ST_SRR1(r31)
	lwz r3, ST_DABR(r31)
	stw r3, ST_SKIPPED_DABR(r31)
	li r3, 0x0
	stw r3, ST_DABR(r31)
	li r3, 0x1
	stw r3, ST_SKIPPING(r31)
	b cmdGo
.LHandleException_9:
	/* Number 0x1F tells the debugger that a watchpoint was hit. */
	li r5, 0x1f
	stw r5, ST_EXCEPTION(r31)
.sym checkexternal, global
	li r4, 0x0
	stw r4, ST_RUNNING(r31)
.Lstopped:
	/* Tell the debugger that the game has stopped, unless it asked for that itself. */
	lis r5, bInStub@h
	ori r5, r5, bInStub@l
	li r4, 0x1
	stw r4, 0x0(r5)
	lwz r4, ST_RUNNING(r31)
	cmpwi r4, 0x0
	bne CommandLoop
	lis r3, StoppedPacket@h
	ori r3, r3, StoppedPacket@l
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	b CommandLoop
.endfn HandleException

/* Takes over the exceptions named by the bits of r3 (bit n is the vector at 0x100 + n * 0x100). r4 tells
 * the SDK which ones it must leave alone. */
.fn InstallVectors, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	/* Tell the SDK that there is a debugger, and which exceptions are not its own. */
	lis r5, 0x8000
	stw r4, 0x44(r5)
	li r0, 0x1
	stw r0, 0x40(r5)
	rlwinm. r4, r3, 0, 29, 29
	beq .LInstallVectors_1
	/* The vector for missing data pages only gets a branch to DSIentry. */
	lis r6, DSIentry@h
	ori r6, r6, DSIentry@l
	lis r4, 0x8000
	ori r4, r4, 0x300
	lis r5, 0x6000
	stw r5, 0x0(r4)
	addi r5, r4, 0x4
	subf r6, r5, r6
	lis r5, 0x4800
	or r6, r6, r5
	stw r6, 0x4(r4)
	rlwinm r3, r3, 0, 30, 28
.LInstallVectors_1:
	/* The vector code, for each of the other bits. */
	lis r5, 0x8000
	ori r5, r5, 0x100
	li r6, 0x1
.LInstallVectors_2:
	and. r4, r3, r6
	beq .LInstallVectors_4
	lis r7, VectorCode-4@h
	ori r7, r7, VectorCode-4@l
	subi r8, r5, 0x4
	addi r9, r7, 0x54
.LInstallVectors_3:
	lwzu r4, 0x4(r7)
	stwu r4, 0x4(r8)
	cmplw r7, r9
	blt .LInstallVectors_3
.LInstallVectors_4:
	addi r5, r5, 0x100
	slwi. r6, r6, 1
	bne .LInstallVectors_2
	/* The vector for program errors has its own. */
	lis r7, ProgramVectorCode-4@h
	ori r7, r7, ProgramVectorCode-4@l
	lis r8, 0x8000
	ori r8, r8, 0x6fc
	addi r9, r7, 0xb0
.LInstallVectors_5:
	lwzu r4, 0x4(r7)
	stwu r4, 0x4(r8)
	cmplw r7, r9
	blt .LInstallVectors_5
	/* The SDK has a copy of its handler at every vector, with the number of the exception in it. Keep the one
	 * from 0x500, which is still there, and change its number from 4 to 6, program errors. */
	lis r7, 0x8000
	ori r7, r7, 0x4fc
	lis r8, NOA_ProgramExc-4@h
	ori r8, r8, NOA_ProgramExc-4@l
	addi r9, r7, 0x104
.LInstallVectors_6:
	lwzu r4, 0x4(r7)
	stwu r4, 0x4(r8)
	cmplw r7, r9
	blt .LInstallVectors_6
	lis r3, 0x3860
	ori r3, r3, 0x4
	lis r4, NOA_ProgramExc-4@h
	ori r4, r4, NOA_ProgramExc-4@l
	addi r5, r4, 0x104
.LInstallVectors_7:
	lwzu r6, 0x4(r4)
	cmplw r3, r6
	beq .LInstallVectors_9
	cmplw r4, r5
	blt .LInstallVectors_7
	lis r3, VectorErrorText@h
	ori r3, r3, VectorErrorText@l
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LInstallVectors_8
	bl OSReport
	b PPCHalt
.LInstallVectors_8:
	bl proviewtty
	b PPCHalt
.LInstallVectors_9:
	subi r4, r4, 0x4
	lis r6, 0x3860
	ori r6, r6, 0x6
	stwu r6, 0x4(r4)
	/* The branch to that handler was made for another place. */
	lis r3, 0x8000
	ori r3, r3, 0x700
	lwz r4, 0x5c(r3)
	lis r5, ProgramVectorCode@h
	ori r5, r5, ProgramVectorCode@l
	subf r5, r3, r5
	add r4, r4, r5
	stw r4, 0x5c(r3)
	/* The new vectors must reach the processor. */
	lis r3, 0x8000
	ori r3, r3, 0x100
	li r4, 0x2000
	bl DCFlushRange
	lis r3, 0x8000
	ori r3, r3, 0x100
	li r4, 0x2000
	bl ICInvalidateRange
	li r3, 0x0
	li r4, 0x2000
	bl ICInvalidateRange
	addi r1, r1, 0x8
	lwz r0, 0x4(r1)
	mtlr r0
	blr
.endfn InstallVectors

/* A handler for missing code pages, for an operating system that calls handlers. Nothing in the game
 * uses it. */
.fn ISIentry, global
	mtsprg 1, r31
	li r31, 0x4
	mtsprg 2, r31
	lis r31, StubState@h
	ori r31, r31, StubState@l
	b EnterFromHandler
.endfn ISIentry

/* The vector for missing data pages branches here, with address translation still off. If the stub itself
 * was copying memory, CopyMemory is made to return 0. */
.fn DSIentry, global
	mtsprg 1, r31
	mfsrr0 r31
	mtsprg 0, r31
	lis r31, DSIentryMapped@h
	ori r31, r31, DSIentryMapped@l
	mtsrr0 r31
	rfi
.endfn DSIentry

/* The same with address translation on. Goes on into EnterFromHandler. */
.fn DSIentryMapped, global
	mfcr r31
	mtsprg 3, r31
	lis r31, StubState@h
	ori r31, r31, StubState@l
	lwz r31, ST_COPYING(r31)
	cmplwi r31, 0x0
	beq .LDSIentryMapped_1
	mfsprg r31, 3
	mtcrf 255, r31
	lis r31, .Lfailed@h
	ori r31, r31, .Lfailed@l
	mtsrr0 r31
	mfsprg r31, 1
	rfi
.LDSIentryMapped_1:
	mfsprg r31, 3
	mtcrf 255, r31
	mfsprg r31, 0
	mtsrr0 r31
	li r31, 0x3
	mtsprg 2, r31
	lis r31, StubState@h
	ori r31, r31, StubState@l
.endfn DSIentryMapped

/* Keeps the registers after ISIentry or DSIentry. */
.fn EnterFromHandler, global
	stw r0, ST_GPR+8*0(r31)
	stw r1, ST_GPR+8*1(r31)
	stw r2, ST_GPR+8*2(r31)
	stw r3, ST_GPR+8*3(r31)
	stw r4, ST_GPR+8*4(r31)
	stw r5, ST_GPR+8*5(r31)
	stw r6, ST_GPR+8*6(r31)
	stw r7, ST_GPR+8*7(r31)
	stw r8, ST_GPR+8*8(r31)
	stw r9, ST_GPR+8*9(r31)
	stw r10, ST_GPR+8*10(r31)
	stw r11, ST_GPR+8*11(r31)
	stw r12, ST_GPR+8*12(r31)
	stw r13, ST_GPR+8*13(r31)
	stw r14, ST_GPR+8*14(r31)
	stw r15, ST_GPR+8*15(r31)
	stw r16, ST_GPR+8*16(r31)
	stw r17, ST_GPR+8*17(r31)
	stw r18, ST_GPR+8*18(r31)
	stw r19, ST_GPR+8*19(r31)
	stw r20, ST_GPR+8*20(r31)
	stw r21, ST_GPR+8*21(r31)
	stw r22, ST_GPR+8*22(r31)
	stw r23, ST_GPR+8*23(r31)
	stw r24, ST_GPR+8*24(r31)
	stw r25, ST_GPR+8*25(r31)
	stw r26, ST_GPR+8*26(r31)
	stw r27, ST_GPR+8*27(r31)
	stw r28, ST_GPR+8*28(r31)
	stw r29, ST_GPR+8*29(r31)
	stw r30, ST_GPR+8*30(r31)
	lis r1, StubStackTop@h
	ori r1, r1, StubStackTop@l
	mflr r28
	mfcr r5
	stw r5, ST_CR(r31)
	mfmsr r5
	stw r5, ST_MSR(r31)
	bl SaveSystemRegisters
	bl SaveFloatRegisters
	mfsprg r4, 1
	mr r5, r28
	mfsrr0 r6
	mfsrr1 r7
	mfsprg r8, 2
	b HandleException
.endfn EnterFromHandler

/* Returns whether the console is linked to SN's own debug station. */
.fn snIsSNTDEV, global
	lis r3, StubState@h
	ori r3, r3, StubState@l
	lwz r3, ST_STATION(r3)
	blr
.endfn snIsSNTDEV

/* Loads the float registers from the thread context at r3, if it holds any. */
.fn LoadThreadFloats, global
	mr r4, r3
	lhz r5, CTX_STATE(r4)
	clrlwi. r5, r5, 31
	beq .LLoadThreadFloats_2
	lfd f0, CTX_FPSCR(r4)
	mtfsf 255, f0
	mfspr r5, HID2
	extrwi. r5, r5, 1, 2
	beq .LLoadThreadFloats_1
	psq_l f0, CTX_PS+8*0(r4), 0, qr0
	psq_l f1, CTX_PS+8*1(r4), 0, qr0
	psq_l f2, CTX_PS+8*2(r4), 0, qr0
	psq_l f3, CTX_PS+8*3(r4), 0, qr0
	psq_l f4, CTX_PS+8*4(r4), 0, qr0
	psq_l f5, CTX_PS+8*5(r4), 0, qr0
	psq_l f6, CTX_PS+8*6(r4), 0, qr0
	psq_l f7, CTX_PS+8*7(r4), 0, qr0
	psq_l f8, CTX_PS+8*8(r4), 0, qr0
	psq_l f9, CTX_PS+8*9(r4), 0, qr0
	psq_l f10, CTX_PS+8*10(r4), 0, qr0
	psq_l f11, CTX_PS+8*11(r4), 0, qr0
	psq_l f12, CTX_PS+8*12(r4), 0, qr0
	psq_l f13, CTX_PS+8*13(r4), 0, qr0
	psq_l f14, CTX_PS+8*14(r4), 0, qr0
	psq_l f15, CTX_PS+8*15(r4), 0, qr0
	psq_l f16, CTX_PS+8*16(r4), 0, qr0
	psq_l f17, CTX_PS+8*17(r4), 0, qr0
	psq_l f18, CTX_PS+8*18(r4), 0, qr0
	psq_l f19, CTX_PS+8*19(r4), 0, qr0
	psq_l f20, CTX_PS+8*20(r4), 0, qr0
	psq_l f21, CTX_PS+8*21(r4), 0, qr0
	psq_l f22, CTX_PS+8*22(r4), 0, qr0
	psq_l f23, CTX_PS+8*23(r4), 0, qr0
	psq_l f24, CTX_PS+8*24(r4), 0, qr0
	psq_l f25, CTX_PS+8*25(r4), 0, qr0
	psq_l f26, CTX_PS+8*26(r4), 0, qr0
	psq_l f27, CTX_PS+8*27(r4), 0, qr0
	psq_l f28, CTX_PS+8*28(r4), 0, qr0
	psq_l f29, CTX_PS+8*29(r4), 0, qr0
	psq_l f30, CTX_PS+8*30(r4), 0, qr0
	psq_l f31, CTX_PS+8*31(r4), 0, qr0
.LLoadThreadFloats_1:
	lfd f0, CTX_FPR+8*0(r4)
	lfd f1, CTX_FPR+8*1(r4)
	lfd f2, CTX_FPR+8*2(r4)
	lfd f3, CTX_FPR+8*3(r4)
	lfd f4, CTX_FPR+8*4(r4)
	lfd f5, CTX_FPR+8*5(r4)
	lfd f6, CTX_FPR+8*6(r4)
	lfd f7, CTX_FPR+8*7(r4)
	lfd f8, CTX_FPR+8*8(r4)
	lfd f9, CTX_FPR+8*9(r4)
	lfd f10, CTX_FPR+8*10(r4)
	lfd f11, CTX_FPR+8*11(r4)
	lfd f12, CTX_FPR+8*12(r4)
	lfd f13, CTX_FPR+8*13(r4)
	lfd f14, CTX_FPR+8*14(r4)
	lfd f15, CTX_FPR+8*15(r4)
	lfd f16, CTX_FPR+8*16(r4)
	lfd f17, CTX_FPR+8*17(r4)
	lfd f18, CTX_FPR+8*18(r4)
	lfd f19, CTX_FPR+8*19(r4)
	lfd f20, CTX_FPR+8*20(r4)
	lfd f21, CTX_FPR+8*21(r4)
	lfd f22, CTX_FPR+8*22(r4)
	lfd f23, CTX_FPR+8*23(r4)
	lfd f24, CTX_FPR+8*24(r4)
	lfd f25, CTX_FPR+8*25(r4)
	lfd f26, CTX_FPR+8*26(r4)
	lfd f27, CTX_FPR+8*27(r4)
	lfd f28, CTX_FPR+8*28(r4)
	lfd f29, CTX_FPR+8*29(r4)
	lfd f30, CTX_FPR+8*30(r4)
	lfd f31, CTX_FPR+8*31(r4)
.LLoadThreadFloats_2:
	blr
.endfn LoadThreadFloats

/* Stores the float registers in the thread context at r3. */
.fn SaveThreadFloats, global
	mr r5, r3
	lhz r3, CTX_STATE(r5)
	ori r3, r3, 0x1
	sth r3, CTX_STATE(r5)
	stfd f0, CTX_FPR+8*0(r5)
	stfd f1, CTX_FPR+8*1(r5)
	stfd f2, CTX_FPR+8*2(r5)
	stfd f3, CTX_FPR+8*3(r5)
	stfd f4, CTX_FPR+8*4(r5)
	stfd f5, CTX_FPR+8*5(r5)
	stfd f6, CTX_FPR+8*6(r5)
	stfd f7, CTX_FPR+8*7(r5)
	stfd f8, CTX_FPR+8*8(r5)
	stfd f9, CTX_FPR+8*9(r5)
	stfd f10, CTX_FPR+8*10(r5)
	stfd f11, CTX_FPR+8*11(r5)
	stfd f12, CTX_FPR+8*12(r5)
	stfd f13, CTX_FPR+8*13(r5)
	stfd f14, CTX_FPR+8*14(r5)
	stfd f15, CTX_FPR+8*15(r5)
	stfd f16, CTX_FPR+8*16(r5)
	stfd f17, CTX_FPR+8*17(r5)
	stfd f18, CTX_FPR+8*18(r5)
	stfd f19, CTX_FPR+8*19(r5)
	stfd f20, CTX_FPR+8*20(r5)
	stfd f21, CTX_FPR+8*21(r5)
	stfd f22, CTX_FPR+8*22(r5)
	stfd f23, CTX_FPR+8*23(r5)
	stfd f24, CTX_FPR+8*24(r5)
	stfd f25, CTX_FPR+8*25(r5)
	stfd f26, CTX_FPR+8*26(r5)
	stfd f27, CTX_FPR+8*27(r5)
	stfd f28, CTX_FPR+8*28(r5)
	stfd f29, CTX_FPR+8*29(r5)
	stfd f30, CTX_FPR+8*30(r5)
	stfd f31, CTX_FPR+8*31(r5)
	mffs f0
	stfd f0, CTX_FPSCR(r5)
	lfd f0, CTX_FPR+8*0(r5)
	mfspr r3, HID2
	extrwi. r3, r3, 1, 2
	beq .LSaveThreadFloats_1
	psq_st f0, CTX_PS+8*0(r5), 0, qr0
	psq_st f1, CTX_PS+8*1(r5), 0, qr0
	psq_st f2, CTX_PS+8*2(r5), 0, qr0
	psq_st f3, CTX_PS+8*3(r5), 0, qr0
	psq_st f4, CTX_PS+8*4(r5), 0, qr0
	psq_st f5, CTX_PS+8*5(r5), 0, qr0
	psq_st f6, CTX_PS+8*6(r5), 0, qr0
	psq_st f7, CTX_PS+8*7(r5), 0, qr0
	psq_st f8, CTX_PS+8*8(r5), 0, qr0
	psq_st f9, CTX_PS+8*9(r5), 0, qr0
	psq_st f10, CTX_PS+8*10(r5), 0, qr0
	psq_st f11, CTX_PS+8*11(r5), 0, qr0
	psq_st f12, CTX_PS+8*12(r5), 0, qr0
	psq_st f13, CTX_PS+8*13(r5), 0, qr0
	psq_st f14, CTX_PS+8*14(r5), 0, qr0
	psq_st f15, CTX_PS+8*15(r5), 0, qr0
	psq_st f16, CTX_PS+8*16(r5), 0, qr0
	psq_st f17, CTX_PS+8*17(r5), 0, qr0
	psq_st f18, CTX_PS+8*18(r5), 0, qr0
	psq_st f19, CTX_PS+8*19(r5), 0, qr0
	psq_st f20, CTX_PS+8*20(r5), 0, qr0
	psq_st f21, CTX_PS+8*21(r5), 0, qr0
	psq_st f22, CTX_PS+8*22(r5), 0, qr0
	psq_st f23, CTX_PS+8*23(r5), 0, qr0
	psq_st f24, CTX_PS+8*24(r5), 0, qr0
	psq_st f25, CTX_PS+8*25(r5), 0, qr0
	psq_st f26, CTX_PS+8*26(r5), 0, qr0
	psq_st f27, CTX_PS+8*27(r5), 0, qr0
	psq_st f28, CTX_PS+8*28(r5), 0, qr0
	psq_st f29, CTX_PS+8*29(r5), 0, qr0
	psq_st f30, CTX_PS+8*30(r5), 0, qr0
	psq_st f31, CTX_PS+8*31(r5), 0, qr0
.LSaveThreadFloats_1:
	blr
.endfn SaveThreadFloats

/* Works out in r12 which bytes a packed load or store covers, one bit per byte from the left. r10 is the
 * kind of number (0 float, 4 and 6 bytes, 5 and 7 half-words), and the instruction in r4 says whether it
 * is a pair or a single one. */
.fn QuantizedMask, global
	li r12, 0xff
	li r0, 0xf0
	cmpwi r10, 0x0
	beq .LQuantizedMask_1
	li r12, 0xf0
	li r0, 0xc0
	andi. r10, r10, 0x1
	bne .LQuantizedMask_1
	li r12, 0xc0
	li r0, 0x80
.LQuantizedMask_1:
	extrwi. r10, r4, 1, 16
	beq .LQuantizedMask_2
	mr r12, r0
.LQuantizedMask_2:
	blr
.endfn QuantizedMask

/* The processor watches eight bytes at a time. This looks at the instruction that hit the watchpoint, works
 * out which bytes it touches and returns 1 if none of them is one that the debugger asked for. */
.fn IsOtherBytes, global
	/* Without a list of bytes every hit counts. */
	mflr r30
	lbz r3, ST_OTHER_BYTES(r31)
	cmpwi r3, 0x0
	beq .Lwatched
	xori r3, r3, 0xff
	/* r5 is the instruction's number, r6 its second number, r11 the address it touched. */
	lwz r4, ST_SRR0(r31)
	lwz r4, 0x0(r4)
	srwi r5, r4, 26
	extrwi r6, r4, 10, 21
	lwz r11, ST_DAR(r31)
	lwz r8, ST_DABR(r31)
	clrrwi r8, r8, 3
	subf r7, r8, r11
	/* r9 and r10 are the values of its two address registers. */
	extrwi. r9, r4, 5, 11
	bne .LIsOtherBytes_1
	li r9, 0x0
	b .LIsOtherBytes_2
.LIsOtherBytes_1:
	slwi r9, r9, 3
	lwzx r9, r9, r31
.LIsOtherBytes_2:
	extrwi r10, r4, 5, 16
	slwi r10, r10, 3
	lwzx r10, r10, r31
	/* 4: packed, with an index register. 31: the others with one. */
	cmpwi r5, 0x4
	beq .LIsOtherBytes_3
	cmpwi r5, 0x1f
	beq .LIsOtherBytes_4
	/* The rest have the distance in the instruction. r8 becomes the address. */
	extsh r8, r4
	add r8, r8, r9
	/* Bytes. */
	cmpwi r5, 0x22
	beq .Lbyte
	cmpwi r5, 0x23
	beq .Lbyte
	cmpwi r5, 0x26
	beq .Lbyte
	cmpwi r5, 0x27
	beq .Lbyte
	/* Half-words. */
	cmpwi r5, 0x2a
	beq .Lhalf
	cmpwi r5, 0x2b
	beq .Lhalf
	cmpwi r5, 0x28
	beq .Lhalf
	cmpwi r5, 0x29
	beq .Lhalf
	cmpwi r5, 0x2c
	beq .Lhalf
	cmpwi r5, 0x2d
	beq .Lhalf
	/* Words and floats. */
	cmpwi r5, 0x20
	beq .Lword
	cmpwi r5, 0x21
	beq .Lword
	cmpwi r5, 0x24
	beq .Lword
	cmpwi r5, 0x25
	beq .Lword
	cmpwi r5, 0x30
	beq .Lword
	cmpwi r5, 0x31
	beq .Lword
	cmpwi r5, 0x34
	beq .Lword
	cmpwi r5, 0x35
	beq .Lword
	/* Doubles. */
	cmpwi r5, 0x32
	beq .Ldouble
	cmpwi r5, 0x33
	beq .Ldouble
	cmpwi r5, 0x36
	beq .Ldouble
	cmpwi r5, 0x37
	beq .Ldouble
	/* Several words. */
	cmpwi r5, 0x2e
	beq .Lmultiple
	cmpwi r5, 0x2f
	beq .Lmultiple
	/* Packed numbers; two tries, as a load and as a store. */
	slwi r8, r4, 20
	srawi r8, r8, 20
	add r8, r8, r9
	extrwi r9, r4, 3, 17
	slwi r9, r9, 3
	addi r9, r9, ST_GQR
	lwzx r9, r9, r31
	extrwi r10, r9, 3, 13
	bl QuantizedMask
	cmpwi r5, 0x38
	beq .Lcompare
	cmpwi r5, 0x39
	beq .Lcompare
	/* The kind for a store goes to r11 by mistake, over the address, so packed stores are judged wrongly. */
	clrlwi r11, r9, 29
	bl QuantizedMask
	cmpwi r5, 0x3c
	beq .Lcompare
	cmpwi r5, 0x3d
	beq .Lcompare
	b .Lwatched
.LIsOtherBytes_3:
	add r8, r9, r10
	extrwi r9, r4, 3, 17
	slwi r9, r9, 3
	addi r9, r9, ST_GQR
	lwzx r9, r9, r31
	extrwi r10, r9, 3, 13
	bl QuantizedMask
	cmpwi r6, 0x6
	beq .Lcompare
	cmpwi r6, 0x26
	beq .Lcompare
	clrlwi r11, r9, 29
	bl QuantizedMask
	cmpwi r6, 0x7
	beq .Lcompare
	cmpwi r6, 0x27
	beq .Lcompare
	b .Lwatched
.LIsOtherBytes_4:
	add r8, r9, r10
	/* Bytes. */
	cmpwi r6, 0x77
	beq .Lbyte
	cmpwi r6, 0x57
	beq .Lbyte
	cmpwi r6, 0xf7
	beq .Lbyte
	cmpwi r6, 0xd7
	beq .Lbyte
	/* Half-words. */
	cmpwi r6, 0x177
	beq .Lhalf
	cmpwi r6, 0x157
	beq .Lhalf
	cmpwi r6, 0x137
	beq .Lhalf
	cmpwi r6, 0x117
	beq .Lhalf
	cmpwi r6, 0x1b7
	beq .Lhalf
	cmpwi r6, 0x197
	beq .Lhalf
	cmpwi r6, 0x316
	beq .Lhalf
	cmpwi r6, 0x396
	beq .Lhalf
	/* Words and floats. */
	cmpwi r6, 0x37
	beq .Lword
	cmpwi r6, 0x17
	beq .Lword
	cmpwi r6, 0xb7
	beq .Lword
	cmpwi r6, 0x97
	beq .Lword
	cmpwi r6, 0x216
	beq .Lword
	cmpwi r6, 0x296
	beq .Lword
	cmpwi r6, 0x237
	beq .Lword
	cmpwi r6, 0x217
	beq .Lword
	cmpwi r6, 0x2b7
	beq .Lword
	cmpwi r6, 0x297
	beq .Lword
	cmpwi r6, 0x3d7
	beq .Lword
	cmpwi r6, 0x14
	beq .Lword
	cmpwi r6, 0x96
	beq .Lword
	/* Doubles. */
	cmpwi r6, 0x277
	beq .Ldouble
	cmpwi r6, 0x257
	beq .Ldouble
	cmpwi r6, 0x2f7
	beq .Ldouble
	cmpwi r6, 0x2d7
	beq .Ldouble
	/* Strings of bytes. */
	cmpwi r6, 0x215
	beq .LIsOtherBytes_6
	cmpwi r6, 0x295
	beq .LIsOtherBytes_6
	mr r8, r9
	cmpwi r6, 0x255
	beq .LIsOtherBytes_5
	cmpwi r6, 0x2d5
	beq .LIsOtherBytes_5
	b .Lwatched
.LIsOtherBytes_5:
	extrwi. r4, r4, 5, 16
	bne .LIsOtherBytes_7
	li r4, 0x20
	b .LIsOtherBytes_7
.LIsOtherBytes_6:
	lwz r4, ST_XER(r31)
	clrlwi r5, r4, 25
.LIsOtherBytes_7:
	/* A string: it may have come here from an earlier byte. */
	subf. r5, r8, r11
	beq .LIsOtherBytes_8
	subf r4, r5, r4
	mr r8, r11
.LIsOtherBytes_8:
	li r12, 0xff
	cmpwi r4, 0x8
	bge .Lcompare
	li r5, 0x8
	subf r4, r4, r5
	slw r12, r12, r4
	andi. r12, r12, 0xff
	b .Lcompare
.Lmultiple:
	/* Several words, the first ones perhaps before this place. */
	subf. r5, r8, r11
	beq .Ldouble
	mr r8, r11
	extrwi r6, r4, 5, 6
	li r4, 0x20
	subf r4, r6, r4
	slwi r4, r4, 2
	subf r4, r5, r4
	cmpwi r4, 0x4
	beq .Lword
	b .Ldouble
.Lbyte:
	/* One byte. */
	li r12, 0x80
	b .Lcompare
.Lhalf:
	/* Two bytes. */
	li r12, 0xc0
	b .Lcompare
.Lword:
	/* Four bytes. */
	li r12, 0xf0
	b .Lcompare
.Ldouble:
	/* Eight bytes. */
	li r12, 0xff
.Lcompare:
	/* Compare with the watched bytes. */
	subf r8, r8, r11
	slw r4, r12, r8
	srw r4, r4, r7
	and. r3, r3, r4
	bne .Lwatched
	li r3, 0x1
	mtlr r30
	blr
.Lwatched:
	li r3, 0x0
	mtlr r30
	blr
.endfn IsOtherBytes
.balign 8, 0

.data
.balign 8
/* 1 while the stub runs: the game is stopped, or waits while a command is carried out. */
.obj bInStub, global
	.4byte 1
	.4byte 0
.endobj bInStub

/* Which exceptions the stub takes: a missing code page, a missing data page, an address that is not aligned. */
.obj SN_ISI, global
	.4byte 1
.endobj SN_ISI
.obj SN_DSI, global
	.4byte 1
.endobj SN_DSI
.obj SN_ALIGNMENT, global
	.4byte 1
.endobj SN_ALIGNMENT

/* Whether single characters of text are collected. */
.obj SN_BUFFERED_TTY, global
	.4byte 1
.endobj SN_BUFFERED_TTY

/* Whether float errors stop the game. */
.obj SN_FPE, global
	.4byte 0
.endobj SN_FPE

/* Set once a command has come from the debugger. */
.obj bConnected, global
	.4byte 0
.endobj bConnected

/* The three links: the SDK's two and SN's own (proview.s). */
.obj CommsEXI2, global
	.4byte EXI2_Init
	.4byte EXI2_EnableInterrupts
	.4byte EXI2_Poll
	.4byte EXI2_ReadN
	.4byte EXI2_WriteN
	.4byte EXI2_Reserve
	.4byte EXI2_Unreserve
.endobj CommsEXI2
.obj CommsDB, global
	.4byte DBInitComm
	.4byte DBInitInterrupts
	.4byte DBQueryData
	.4byte DBRead
	.4byte DBWrite
	.4byte DBOpen
	.4byte DBClose
.endobj CommsDB
.obj CommsSN, global
	.4byte SNInitComm
	.4byte SNInitInterrupts
	.4byte SNQueryData
	.4byte SNRead
	.4byte SNWrite
	.4byte SNOpen
	.4byte SNClose
.endobj CommsSN

/* The SDK's PPCHalt: sync, nop, li r3, 0, nop, and a branch to the second instruction. */
.obj HaltCode, global
	.4byte 0x7c0004ac
	.4byte 0x60000000
	.4byte 0x38600000
	.4byte 0x60000000
	.4byte 0x4bfffff4
	.4byte -1
	.4byte 0
.endobj HaltCode

.obj CommandTable, global
	.4byte cmdNop                 /* 0 */
	.4byte cmdWriteRegisters      /* 1 */
	.4byte cmdReadRegisters       /* 2 */
	.4byte cmdRecvMem             /* 3 */
	.4byte cmdSendMem             /* 4 */
	.4byte cmdGo                  /* 5 */
	.4byte cmdStop                /* 6 */
	.4byte cmdNop                 /* 7 */
	.4byte cmdStatus              /* 8 */
	.4byte cmdNop                 /* 9 */
	.4byte cmdNop                 /* 10 */
	.4byte cmdModuleList          /* 11 */
	.4byte cmdThreadList          /* 12 */
	.4byte cmdNop                 /* 13 */
	.4byte cmdStartProgram        /* 14 */
	.4byte cmdReset               /* 15 */
	.4byte cmdDisconnect          /* 16 */
	.4byte cmdTuner               /* 17 */
	.4byte cmdConsoleInfo         /* 18 */
	.4byte cmdDVDEmu              /* 19 */
.endobj CommandTable

/* Tells the debugger that the game has stopped. */
.obj StoppedPacket, global
	.byte 7, 0, 0, 0
	.4byte 0
.endobj StoppedPacket

.obj IntModeText, global
	.string "\nInt mode enabled\n\0"
.endobj IntModeText
.obj ReadErrorText, global
	.string "*** CMD READ ERROR ***\n\0"
.endobj ReadErrorText
.obj BadCommandText, global
	.string "*** BAD COMMAND ***\n\0"
.endobj BadCommandText
.obj WaitText, global
	.string "WAIT...\n\0"
.endobj WaitText
.obj PauseText, global
	.string "snPause() : Stopped.\n\0"
.endobj PauseText
.obj VectorErrorText, global
	.string "Fatal error: Can't patch exc vector\n\0"
.endobj VectorErrorText
.obj CommsErrorText, global
	.string "Comms Error\n\0"
.endobj CommsErrorText
	.space 0x10

.bss
.balign 32
.obj StubStack, global
	.space 0x1000
.endobj StubStack
.obj StubStackTop, global
	.space 0x20
.endobj StubStackTop

.obj StubState, global
	.space ST_PACKET + 8 + 0x8000
.endobj StubState

/* The game's own handler for program errors. */
.obj NOA_ProgramExc, global
	.space 0x104
.endobj NOA_ProgramExc

/* What the disc drive says about itself. */
.balign 32
.obj DriveDescription, global
	.space 0x20
.endobj DriveDescription

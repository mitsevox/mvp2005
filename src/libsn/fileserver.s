/* SN ProDG's file server: lets the game use files of the computer that the debugger runs on. The game calls
 * PCopen, PCread and the others; with a debugger their first instruction is an invalid one, which brings the
 * call into the debugger's stub (ppcdown.s) and from there to snFileserver.
 *
 * Hand-written assembly in SN's library, the same code as in emoose/re4 @ feb6805b (src/lib/fileserver.c).
 * SN's names are from there (Resident Evil 4's symbol file has them); the others are ours. */

.include "macros.inc"

/* The parts of the stub's state that are used here; ppcdown.s has the whole list. */
.set ST_GPR, 0x0
.set ST_SRR0, 0x370
.set ST_SRR1, 0x378
.set ST_COMMS_QUERY, 0x69c  /* returns how many bytes have come */
.set ST_COMMS_READ, 0x6a0  /* reads */
.set ST_COMMS_WRITE, 0x6a4  /* writes */
.set ST_BYTES_WAITING, 0x6b4  /* how many bytes have come */
.set ST_BYTES_READ, 0x6b8  /* how many of them fit in the packet */
.set ST_STATION, 0x6d0  /* 1: SN's own debug station */
.set ST_PACKET, 0x700  /* a packet: the command, */
.set ST_PACKET_PARAMETER, 0x701  /* its parameter, */
.set ST_PACKET_LENGTH, 0x702  /* the number of bytes behind it, low byte first, */
.set ST_PACKET_ADDRESS, 0x704  /* an address, low byte first, */
.set ST_PACKET_DATA, 0x708  /* and the bytes, up to 0x8000 */

.text
.balign 4

/* The game called a function of the file server; r3 is its number. The first seven are sent to the debugger's
 * computer, which then has the game's memory read or written with the usual commands until it answers. */
.fn snFileserver, global
	cmpwi r3, 0x7
	bge FS_Async
	slwi r7, r3, 2
	lis r6, FS_Commands@h
	ori r6, r6, FS_Commands@l
	lwz r3, ST_GPR+8*3(r31)
	lwz r4, ST_GPR+8*4(r31)
	lwz r5, ST_GPR+8*5(r31)
	lwzx r6, r7, r6
	lis r7, FS_Request@h
	ori r7, r7, FS_Request@l
	stb r6, 0x8(r7)
	li r8, 0x10
	li r6, 0x2
	sthbrx r8, r6, r7
	stw r3, 0xc(r7)
	stw r4, 0x10(r7)
	stw r5, 0x14(r7)
	mr r3, r7
	li r4, 0x18
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	li r4, 0x0
	lis r3, FS_bStop@h
	ori r3, r3, FS_bStop@l
	stw r4, 0x0(r3)
.sym FS_Serve, global
	/* Serve the computer until its answer comes. */
	li r3, 0x0
	stw r3, ST_BYTES_WAITING(r31)
.LsnFileserver_1:
	lwz r0, ST_COMMS_QUERY(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq .LsnFileserver_1
	stw r3, ST_BYTES_WAITING(r31)
	cmplwi r3, 0x8008
	ble .LsnFileserver_2
	lis r3, 0x0
	ori r3, r3, 0x8008
.LsnFileserver_2:
	mr r4, r3
	stw r4, ST_BYTES_READ(r31)
	addi r3, r31, ST_PACKET
	lwz r0, ST_COMMS_READ(r31)
	mtlr r0
	blrl
	cmpwi r3, 0x0
	beq .LsnFileserver_4
	lis r3, FS_ReadErrorText@h
	ori r3, r3, FS_ReadErrorText@l
.Lreport:
	lwz r4, ST_STATION(r31)
	cmpwi r4, 0x0
	bne .LsnFileserver_3
	bl OSReport
	b FS_Serve
.LsnFileserver_3:
	bl proviewtty
	b FS_Serve
.LsnFileserver_4:
	lbz r3, ST_PACKET(r31)
	cmplwi r3, 0x14
	blt .LsnFileserver_5
	lis r3, FS_BadCommandText@h
	ori r3, r3, FS_BadCommandText@l
	b .Lreport
.LsnFileserver_5:
	slwi r3, r3, 2
	lis r4, FS_CommandTable@h
	ori r4, r4, FS_CommandTable@l
	lwzx r5, r3, r4
	mtlr r5
	blrl
	b FS_Serve
.endfn snFileserver

/* The computer's answer. It is sent back, and its first word is what the function returns. */
.fn cmdFS_ACK, global
	li r4, 0x0
	sth r4, ST_PACKET_LENGTH(r31)
	addi r3, r31, ST_PACKET
	li r4, 0x8
	lwz r0, ST_COMMS_WRITE(r31)
	mtlr r0
	blrl
	lwz r3, ST_PACKET_DATA(r31)
.endfn cmdFS_ACK

/* Goes on with the game, which gets r3 from its call. If a stop came in the meantime, it stops right after. */
.fn FS_Continue, global
	stw r3, ST_GPR+8*3(r31)
	lwz r3, ST_SRR0(r31)
	addi r3, r3, 0x4
	stw r3, ST_SRR0(r31)
	lis r3, FS_bStop@h
	ori r3, r3, FS_bStop@l
	lwz r3, 0x0(r3)
	cmpwi r3, 0x0
	beq cmdGo
	lwz r3, ST_SRR1(r31)
	ori r3, r3, 0x400
	stw r3, ST_SRR1(r31)
	b cmdGo
.endfn FS_Continue

/* The debugger wants to stop: that waits for the end of the call. */
.fn cmdFS_STOP, global
	li r4, 0x1
	lis r3, FS_bStop@h
	ori r3, r3, FS_bStop@l
	stw r4, 0x0(r3)
	b FS_Serve
.endfn cmdFS_STOP

/* The computer went away: the function returns -1. */
.fn cmdFS_HostDisconnect, global
	li r4, 0x1
	lis r3, FS_bStop@h
	ori r3, r3, FS_bStop@l
	stw r4, 0x0(r3)
	lis r3, 0xffff
	ori r3, r3, 0xffff
	b FS_Continue
.endfn cmdFS_HostDisconnect

/* The other functions: 7 waits for the end of a transfer, 8 and 10 start to read, 9 and 11 to write. */
.fn FS_Async, global
	mr r30, r3
	lwz r3, ST_GPR+8*3(r31)
	lwz r4, ST_GPR+8*4(r31)
	lwz r5, ST_GPR+8*5(r31)
	lwz r6, ST_GPR+8*6(r31)
	li r7, -0x1
	li r8, 0x0
	cmpwi r30, 0x7
	beq .LFS_Async_3
	cmpwi r30, 0xa
	beq .LFS_Async_1
	cmpwi r30, 0xb
	beq .LFS_Async_2
	li r8, 0x1
	cmpwi r30, 0x8
	bne .LFS_Async_2
.LFS_Async_1:
	bl PCreadAsyncInit
	b .LFS_Async_4
.LFS_Async_2:
	bl PCwriteAsyncInit
	b .LFS_Async_4
.LFS_Async_3:
	bl CompleteAsync
.LFS_Async_4:
	stw r3, ST_GPR+8*3(r31)
	lwz r3, ST_SRR0(r31)
	addi r3, r3, 0x4
	stw r3, ST_SRR0(r31)
	b cmdGo
.endfn FS_Async

/* Turns the file functions on: the first instruction of each becomes an invalid one, its number, which
 * brings the call into the stub. */
.fn snInitFileserver, global
	li r3, 0x10
	lis r4, PCinit@h
	ori r4, r4, PCinit@l
	stw r3, 0x0(r4)
	li r3, 0x11
	lis r4, PCcreat@h
	ori r4, r4, PCcreat@l
	stw r3, 0x0(r4)
	li r3, 0x12
	lis r4, PCopen@h
	ori r4, r4, PCopen@l
	stw r3, 0x0(r4)
	li r3, 0x13
	lis r4, PCclose@h
	ori r4, r4, PCclose@l
	stw r3, 0x0(r4)
	li r3, 0x14
	lis r4, PCread@h
	ori r4, r4, PCread@l
	stw r3, 0x0(r4)
	li r3, 0x15
	lis r4, PCwrite@h
	ori r4, r4, PCwrite@l
	stw r3, 0x0(r4)
	li r3, 0x16
	lis r4, PClseek@h
	ori r4, r4, PClseek@l
	stw r3, 0x0(r4)
	li r3, 0x17
	lis r4, PCsync@h
	ori r4, r4, PCsync@l
	stw r3, 0x0(r4)
	li r3, 0x18
	lis r4, PCreadAsync@h
	ori r4, r4, PCreadAsync@l
	stw r3, 0x0(r4)
	li r3, 0x19
	lis r4, PCwriteAsync@h
	ori r4, r4, PCwriteAsync@l
	stw r3, 0x0(r4)
	li r3, 0x1a
	lis r4, PCreadAsync2@h
	ori r4, r4, PCreadAsync2@l
	stw r3, 0x0(r4)
	li r3, 0x1b
	lis r4, PCwriteAsync2@h
	ori r4, r4, PCwriteAsync2@l
	stw r3, 0x0(r4)
	blr
.endfn snInitFileserver

/* What the file functions do without a debugger: print a message and return -1. */
.fn NoFileserver, global
	mflr r0
	stw r0, 0x4(r1)
	stwu r1, -0x8(r1)
	lis r3, FS_NotAvailableText@h
	ori r3, r3, FS_NotAvailableText@l
	bl OSReport
	li r3, -0x1
	addi r1, r1, 0x8
	lwz r0, 0x4(r1)
	mtlr r0
	blr
.endfn NoFileserver

/* The file functions. snInitFileserver changes the first instruction of each. */
.fn PCinit, global
	b NoFileserver
	blr
.endfn PCinit

.fn PCcreat, global
	b NoFileserver
	blr
.endfn PCcreat

.fn PCopen, global
	b NoFileserver
	blr
.endfn PCopen

.fn PCclose, global
	b NoFileserver
	blr
.endfn PCclose

.fn PCread, global
	b NoFileserver
	blr
.endfn PCread

.fn PCwrite, global
	b NoFileserver
	blr
.endfn PCwrite

.fn PClseek, global
	b NoFileserver
	blr
.endfn PClseek

.fn PCsync, global
	b NoFileserver
	blr
.endfn PCsync

.fn PCreadAsync, global
	b NoFileserver
	blr
.endfn PCreadAsync

.fn PCwriteAsync, global
	b NoFileserver
	blr
.endfn PCwriteAsync

.fn PCreadAsync2, global
	b NoFileserver
	blr
.endfn PCreadAsync2

.fn PCwriteAsync2, global
	b NoFileserver
	blr
.endfn PCwriteAsync2

.data
.balign 32
/* The number that the computer knows each of the first seven functions by. */
.obj FS_Commands, global
	.4byte 1, 2, 3, 4, 5, 6, 7
.endobj FS_Commands

/* The commands that the computer may send before its answer. */
.obj FS_CommandTable, global
	.4byte cmdNop                 /* 0 */
	.4byte cmdNop                 /* 1 */
	.4byte cmdNop                 /* 2 */
	.4byte cmdRecvMem             /* 3 */
	.4byte cmdSendMem             /* 4 */
	.4byte cmdNop                 /* 5 */
	.4byte cmdFS_STOP             /* 6 */
	.4byte cmdNop                 /* 7 */
	.4byte cmdNop                 /* 8 */
	.4byte cmdNop                 /* 9 */
	.4byte cmdFS_ACK              /* 10 */
	.4byte cmdNop                 /* 11 */
	.4byte cmdNop                 /* 12 */
	.4byte cmdNop                 /* 13 */
	.4byte cmdNop                 /* 14 */
	.4byte cmdReset               /* 15 */
	.4byte cmdFS_HostDisconnect   /* 16 */
	.4byte cmdNop                 /* 17 */
	.4byte cmdNop                 /* 18 */
	.4byte cmdNop                 /* 19 */
.endobj FS_CommandTable

/* The request: command 9, the function's number and three of its arguments. */
.balign 32
.obj FS_Request, global
	.byte 9
	.space 0x17
.endobj FS_Request

/* 1: the debugger wants the game to stop after the call. */
.obj FS_bStop, global
	.4byte 0
.endobj FS_bStop

.obj FS_ReadErrorText, global
	.string "*** FS CMD READ ERROR ***\n\0"
.endobj FS_ReadErrorText
.obj FS_BadCommandText, global
	.string "*** FS BAD COMMAND ***\n\0"
.endobj FS_BadCommandText
.obj FS_NotAvailableText, global
	.string "File server function not available in non debug mode\n\0"
.endobj FS_NotAvailableText
.balign 32

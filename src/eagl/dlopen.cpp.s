	.file	"dlopen.cpp"
gcc2_compiled.:
	.section	".rodata"
	.align 2
.LC0:
	.string	"EAGL::dynamic destructor list"
	.section	".text"
	.align 2
	.globl RunConstructors__Q24EAGL13DynamicLoader
	.type	 RunConstructors__Q24EAGL13DynamicLoader,@function
RunConstructors__Q24EAGL13DynamicLoader:
.L_fRunConstructors__Q24EAGL13DynamicLoader_s:
	stwu 1,-56(1)
	mflr 0
	stmw 25,28(1)
	stw 0,60(1)
	mr 29,3
	li 26,0
	li 31,0
	bl GetSymbolCount__CQ24EAGL13DynamicLoader
	mr 25,3
	cmpw 0,26,25
	bc 4,0,.L35        # bge  cr0
	lis 30,_Q24EAGL13DynamicLoader.gConsPool@ha
.L37:
	addi 3,1,8
	mr 4,29
	mr 5,31
	bl GetSymbol__CQ24EAGL13DynamicLoaderi
	lwz 0,20(1)
	cmpwi 0,0,0
	bc 12,2,.L36        # beq  cr0
	lwz 4,12(1)
	la 3,_Q24EAGL13DynamicLoader.gConsPool@l(30)
	bl FindConstructor__Q24EAGL15ConstructorPoolPCc
	cmpwi 0,3,0
	bc 12,2,.L36        # beq  cr0
	addi 26,26,1
.L36:
	addi 31,31,1
	cmpw 0,31,25
	bc 12,0,.L37        # blt  cr0
.L35:
	cmpwi 0,26,0
	bc 4,1,.L40        # ble  cr0
	lis 9,_12EAGLInternal.EAGLMalloc@ha
	lis 4,.LC0@ha
	lwz 0,_12EAGLInternal.EAGLMalloc@l(9)
	slwi 3,26,3
	la 4,.LC0@l(4)
	li 26,0
	mtlr 0
	li 27,0
	blrl
	stw 3,8(29)
	cmpw 0,26,25
	bc 4,0,.L40        # bge  cr0
	li 28,0
.L44:
	addi 3,1,8
	mr 4,29
	mr 5,27
	bl GetSymbol__CQ24EAGL13DynamicLoaderi
	lwz 0,20(1)
	cmpwi 0,0,0
	bc 12,2,.L43        # beq  cr0
	lis 30,_Q24EAGL13DynamicLoader.gConsPool@ha
	lwz 4,12(1)
	la 3,_Q24EAGL13DynamicLoader.gConsPool@l(30)
	bl FindConstructor__Q24EAGL15ConstructorPoolPCc
	mr. 31,3
	bc 12,2,.L43        # beq  cr0
	lwz 4,12(1)
	la 3,_Q24EAGL13DynamicLoader.gConsPool@l(30)
	addi 26,26,1
	bl FindDestructor__Q24EAGL15ConstructorPoolPCc
	mr 30,3
	mr 4,29
	lwz 3,16(1)
	mtlr 31
	lwz 5,8(1)
	blrl
	lwz 9,8(29)
	stwx 30,28,9
	lwz 11,8(29)
	lwz 0,16(1)
	add 11,28,11
	stw 0,4(11)
	addi 28,28,8
.L43:
	addi 27,27,1
	cmpw 0,27,25
	bc 12,0,.L44        # blt  cr0
.L40:
	stw 26,4(29)
	lwz 0,60(1)
	mtlr 0
	lmw 25,28(1)
	la 1,56(1)
	blr
.Lfe1:
	.size	 RunConstructors__Q24EAGL13DynamicLoader,.Lfe1-RunConstructors__Q24EAGL13DynamicLoader
	.section	".rodata"
	.align 2
.LC1:
	.string	"\n------------------------------------\n"
	.align 2
.LC2:
	.string	"ERROR: DynamicLoader::Resolve - Failed to resolve the following undefined\nrelocation symbol(s):\n\n"
	.align 2
.LC3:
	.string	"   %s\n"
	.align 2
.LC4:
	.string	"dlopen: Relocation to a symbol type I don't understand! (symbol %s type %d)\n"
	.align 2
.LC5:
	.string	"dlopen: Result of patching jmp instruction is outside of range of possible jump. (%x vs. %x) Aborting.\n"
	.align 2
.LC6:
	.string	"dlopen: Cannot deal with GP relative relocations. Aborting\n"
	.align 2
.LC7:
	.string	"dlopen: Cannot deal with MIPS_LITERAL relocation yet\n"
	.align 2
.LC8:
	.string	"dlopen: Cannot deal with MIPS_GOT16 relocation yet\n"
	.align 2
.LC9:
	.string	"dlopen: Cannot deal with relocation type %d yet\n"
	.align 2
.LC10:
	.ascii	"\nPossible causes:\n    - You forgot to add the symbol to th"
	.ascii	"e global symbol pool before loading\n      this ELF.\n    - "
	.ascii	"You forgot to provide an address if using an address callbac"
	.ascii	"k function.\n    - You forgot to load another ELF that conta"
	.ascii	"ins the symbol before loading"
	.string	"\n      this ELF.\n    - If a missing symbol is a rendermethod, you may have forgotten to force\n      linkage.  The code does not explicitly reference rendermethods, so the\n      linker likes to optimize them out.\n    - There is a problem with the ELF file.\n"
	.align 2
.LC11:
	.string	"------------------------------------\n\n"
	.section	".text"
	.align 2
	.globl Resolve__Q24EAGL13DynamicLoader
	.type	 Resolve__Q24EAGL13DynamicLoader,@function
Resolve__Q24EAGL13DynamicLoader:
.L_fResolve__Q24EAGL13DynamicLoader_s:
	stwu 1,-248(1)
	mflr 0
	stmw 14,176(1)
	stw 0,252(1)
	mr 20,3
	lwz 26,0(20)
	cmpwi 0,26,0
	bc 12,2,.L133        # beq  cr0
	lwz 0,12(26)
	cmpwi 0,0,0
	bc 4,2,.L133        # bne  cr0
	li 0,1
	lwz 16,28(26)
	stw 0,12(26)
	li 15,0
	lwz 19,24(26)
	li 21,0
	lhz 0,48(16)
	li 11,0
	cmpw 0,15,0
	bc 4,0,.L51        # bge  cr0
.L53:
	mulli 9,11,40
	addi 11,11,1
	stw 11,172(1)
	add 9,9,19
	lwz 0,4(9)
	cmpwi 0,0,9
	bc 4,2,.L52        # bne  cr0
	lwz 11,20(9)
	cmpwi 0,11,0
	bc 4,0,.L55        # bge  cr0
	addi 11,11,7
.L55:
	lwz 0,24(9)
	srawi 11,11,3
	cmpwi 0,11,0
	stw 0,168(1)
	addi 11,11,-1
	lwz 23,28(9)
	lwz 25,16(9)
	bc 12,2,.L52        # beq  cr0
	li 18,1
	addi 22,19,40
.L58:
	lwz 10,0(25)
	addi 14,11,-1
	lwz 11,4(25)
	li 24,0
	rlwinm 9,10,0,0xffff
	addi 17,25,8
	rlwinm 7,9,8,16,23
	rlwinm 0,11,0,0xffff
	srwi 9,9,8
	srwi 10,10,16
	rlwinm 8,0,8,16,23
	or 7,7,9
	srwi 0,0,8
	rlwinm 9,10,8,16,23
	srwi 11,11,16
	or 8,8,0
	srwi 10,10,8
	rlwinm 0,11,8,16,23
	or 9,9,10
	slwi 7,7,16
	srwi 11,11,8
	or 9,9,7
	or 0,0,11
	slwi 8,8,16
	stw 9,0(25)
	or 0,0,8
	lwz 9,168(1)
	rlwinm 11,0,28,4,27
	stw 0,4(25)
	add 31,9,11
.L65:
	lbz 0,12(31)
	mr 6,0
	rlwinm 0,0,0,28,31
	cmpwi 0,0,3
	bc 12,1,.L102        # bgt  cr0
	cmpwi 0,0,0
	bc 12,0,.L102        # blt  cr0
	lhz 9,14(31)
	cmpwi 0,9,0
	bc 4,1,.L71        # ble  cr0
	lhz 0,48(16)
	cmpw 0,9,0
	bc 4,0,.L71        # bge  cr0
	mulli 9,9,40
	add 9,9,19
	lwz 24,16(9)
	b .L72
.L134:
	sth 18,14(31)
	li 9,2
	b .L135
.L71:
	lis 9,_Q24EAGL6Loader.gOpenObjects@ha
	lwz 30,_Q24EAGL6Loader.gOpenObjects@l(9)
	cmpwi 0,30,0
	bc 12,2,.L74        # beq  cr0
.L76:
	cmpw 0,30,26
	bc 12,2,.L75        # beq  cr0
	lwz 0,8(26)
	mr 3,30
	lwz 4,0(31)
	add 4,0,4
	bl dlsym__FPvPCc
	mr. 3,3
	bc 4,2,.L134        # bne  cr0
.L75:
	lwz 30,0(30)
	cmpwi 0,30,0
	bc 4,2,.L76        # bne  cr0
.L74:
	lwz 9,1068(26)
	cmpwi 0,9,0
	bc 12,2,.L80        # beq  cr0
	lwz 0,8(26)
	addi 4,1,152
	lwz 3,0(31)
	mtlr 9
	add 3,0,3
	blrl
	lwz 0,152(1)
	cmpwi 0,0,0
	bc 12,2,.L80        # beq  cr0
	sth 18,14(31)
	li 9,3
	b .L135
.L80:
	lwz 0,0(31)
	lis 3,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	lwz 4,8(26)
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(3)
	addi 5,1,156
	add 4,4,0
	bl Search__Q24EAGL10SymbolPoolPCcRb
	lwz 0,156(1)
	cmpwi 0,0,0
	bc 12,2,.L82        # beq  cr0
	sth 18,14(31)
	li 9,4
.L135:
	lwz 0,16(22)
	stb 9,13(31)
	subf 0,0,3
	stw 0,4(31)
	b .L65
.L82:
	stw 0,136(1)
	stw 0,144(1)
	lwz 0,0(31)
	lwz 3,8(26)
	add 3,3,0
	stw 3,136(1)
	lwz 0,0(31)
	lwz 30,8(26)
	add 30,30,0
	bl strlen
	add 30,30,3
	addi 9,30,1
	stw 9,140(1)
	lbz 0,1(30)
	cmpwi 0,0,127
	bc 4,2,.L85        # bne  cr0
	addi 0,9,1
	stw 0,140(1)
	b .L86
.L85:
	stw 30,140(1)
.L86:
	lis 29,kRuntimeAlloc@ha
	lwz 30,136(1)
	la 3,kRuntimeAlloc@l(29)
	bl strlen
	mr 5,3
	mr 4,30
	la 3,kRuntimeAlloc@l(29)
	bl strncmp
	mr. 27,3
	bc 4,2,.L87        # bne  cr0
	la 3,kRuntimeAlloc@l(29)
	lis 30,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@ha
	bl strlen
	lwz 0,136(1)
	lwz 4,140(1)
	add 29,0,3
	la 3,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@l(30)
	bl FindConstructor__Q24EAGL27RuntimeAllocConstructorPoolPCc
	mr. 28,3
	bc 12,2,.L87        # beq  cr0
	lwz 4,140(1)
	la 3,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@l(30)
	bl FindDestructor__Q24EAGL27RuntimeAllocConstructorPoolPCc
	mr 30,3
	stw 27,164(1)
	mr 3,29
	mr 4,20
	addi 5,1,160
	addi 6,1,164
	lwz 7,136(1)
	mtlr 28
	blrl
	lwz 0,164(1)
	stw 3,144(1)
	cmpwi 0,0,0
	bc 12,2,.L89        # beq  cr0
	cmpwi 0,3,0
	bc 12,2,.L89        # beq  cr0
	lis 9,_12EAGLInternal.EAGLMalloc@ha
	li 3,16
	lwz 0,_12EAGLInternal.EAGLMalloc@l(9)
	li 4,0
	mtlr 0
	blrl
	lwz 0,144(1)
	lwz 9,160(1)
	stw 27,12(3)
	stw 30,0(3)
	stw 0,4(3)
	stw 9,8(3)
	lwz 0,12(20)
	stw 0,12(3)
	stw 3,12(20)
.L89:
	sth 18,14(31)
	li 0,5
	lwz 9,144(1)
	lwz 11,16(22)
	stb 0,13(31)
	subf 9,11,9
	stw 9,4(31)
	b .L65
.L87:
	cmpwi 0,15,0
	bc 4,2,.L93        # bne  cr0
	lis 4,.LC1@ha
	li 3,0
	la 4,.LC1@l(4)
	li 15,1
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	lis 4,.LC2@ha
	li 3,0
	la 4,.LC2@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L93:
	cmpwi 0,21,31
	bc 12,1,.L72        # bgt  cr0
	li 8,0
	li 10,0
	cmpw 0,8,21
	bc 4,0,.L96        # bge  cr0
	lwz 0,8(26)
	addi 5,1,8
	lwz 9,0(31)
	mr 6,0
	lwz 11,8(1)
	add 0,0,9
	mr 7,9
	cmpw 0,0,11
	b .L136
.L97:
	addi 10,10,1
	cmpw 0,10,21
	bc 4,0,.L96        # bge  cr0
	slwi 0,10,2
	add 11,6,7
	lwzx 9,5,0
	cmpw 0,11,9
.L136:
	bc 4,2,.L97        # bne  cr0
	li 8,1
.L96:
	cmpwi 0,8,0
	bc 4,2,.L72        # bne  cr0
	lwz 0,8(26)
	slwi 10,21,2
	lwz 9,0(31)
	addi 11,1,8
	lis 4,.LC3@ha
	addi 21,21,1
	add 0,0,9
	la 4,.LC3@l(4)
	stwx 0,11,10
	li 3,0
	lwz 0,8(26)
	lwz 5,0(31)
	add 5,0,5
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L72:
	lwz 0,4(31)
	add 24,24,0
	b .L66
.L102:
	lwz 5,0(31)
	lis 4,.LC4@ha
	lwz 0,8(26)
	la 4,.LC4@l(4)
	li 3,0
	rlwinm 6,6,0,28,31
	add 5,0,5
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L66:
	lwz 8,0(25)
	lwzx 11,23,8
	add 31,23,8
	rlwinm 9,11,0,0xffff
	srwi 11,11,16
	rlwinm 10,9,8,16,23
	rlwinm 0,11,8,16,23
	srwi 9,9,8
	or 10,10,9
	srwi 11,11,8
	slwi 10,10,16
	or 0,0,11
	or 0,0,10
	stwx 0,23,8
	lbz 0,7(25)
	cmpwi 0,0,7
	bc 12,2,.L117        # beq  cr0
	bc 12,1,.L127        # bgt  cr0
	cmpwi 0,0,3
	bc 12,2,.L107        # beq  cr0
	bc 12,1,.L128        # bgt  cr0
	cmpwi 0,0,0
	bc 12,0,.L125        # blt  cr0
	cmpwi 0,0,1
	bc 4,1,.L107        # ble  cr0
	b .L111
.L128:
	cmpwi 0,0,5
	bc 12,2,.L115        # beq  cr0
	bc 12,1,.L114        # bgt  cr0
	b .L112
.L127:
	cmpwi 0,0,11
	bc 12,1,.L129        # bgt  cr0
	cmpwi 0,0,10
	bc 4,0,.L125        # bge  cr0
	cmpwi 0,0,8
	bc 12,2,.L118        # beq  cr0
	cmpwi 0,0,9
	bc 12,2,.L119        # beq  cr0
	b .L125
.L129:
	cmpwi 0,0,12
	bc 12,2,.L117        # beq  cr0
	b .L125
.L111:
	lwz 0,0(31)
	add 0,0,24
	stw 0,0(31)
	b .L107
.L112:
	lwz 0,0(31)
	addi 5,31,4
	rlwinm 11,5,0,0,5
	rlwinm 0,0,2,4,29
	add 24,24,0
	rlwinm 9,24,0,0,5
	cmpw 0,11,9
	bc 12,2,.L113        # beq  cr0
	lis 4,.LC5@ha
	li 3,0
	la 4,.LC5@l(4)
	mr 6,24
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L113:
	lwz 0,0(31)
	rlwinm 9,24,30,6,31
	rlwinm 0,0,0,0,5
	or 0,0,9
	stw 0,0(31)
	b .L107
.L114:
	lhzx 0,23,8
	add 0,0,24
	sthx 0,23,8
	b .L107
.L115:
	lhzx 0,23,8
	srwi 9,24,16
	add 0,0,9
	sthx 0,23,8
	b .L107
.L117:
	lis 4,.LC6@ha
	li 3,0
	la 4,.LC6@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L107
.L118:
	lis 4,.LC7@ha
	li 3,0
	la 4,.LC7@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L107
.L119:
	lis 4,.LC8@ha
	li 3,0
	la 4,.LC8@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L107
.L125:
	lis 4,.LC9@ha
	lbz 5,7(25)
	la 4,.LC9@l(4)
	li 3,0
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L107:
	mr 11,14
	mr 25,17
	cmpwi 0,11,-1
	bc 4,2,.L58        # bne  cr0
.L52:
	lhz 0,48(16)
	lwz 11,172(1)
	cmpw 0,11,0
	bc 12,0,.L53        # blt  cr0
.L51:
	cmpwi 0,15,0
	bc 12,2,.L132        # beq  cr0
	lis 4,.LC10@ha
	li 3,0
	la 4,.LC10@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	lis 4,.LC11@ha
	li 3,0
	la 4,.LC11@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L132:
	mr 3,20
	bl RunConstructors__Q24EAGL13DynamicLoader
	li 0,1
	stw 0,44(20)
.L133:
	lwz 0,252(1)
	mtlr 0
	lmw 14,176(1)
	la 1,248(1)
	blr
.Lfe2:
	.size	 Resolve__Q24EAGL13DynamicLoader,.Lfe2-Resolve__Q24EAGL13DynamicLoader
	.section	".rodata"
	.align 2
.LC12:
	.string	".symtab"
	.align 2
.LC13:
	.string	".strtab"
	.align 2
.LC14:
	.string	":::"
	.align 2
.LC15:
	.string	"dlopen: non empty SHT_RELA section seen. Not supported.\n"
	.align 2
.LC16:
	.string	"dlopen: SHT_HASH section seen. Not supported.\n"
	.align 2
.LC17:
	.string	"dlopen: SHT_NOBITS section with data seen. Not supported.\n"
	.align 2
.LC18:
	.string	"dlopen: SHT_SHLIB section seen. Not supported.\n"
	.align 2
.LC19:
	.string	"dlopen: SHT_DYNSYM section seen. Not supported.\n"
	.align 2
.LC20:
	.string	"Unknown section type %d (section %d). Aborting dynamic loading.\n"
	.align 2
.LC21:
	.string	"dlopen: Failed to find a symbol table. Aborting\n"
	.align 2
.LC22:
	.string	"EAGL::dynamic symbols"
	.align 2
.LC23:
	.string	"EAGL::dynamic symbols 2"
	.section	".text"
	.align 2
	.globl Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv
	.type	 Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv,@function
Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv:
.L_fInitialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv_s:
	stwu 1,-248(1)
	mflr 0
	stmw 14,176(1)
	stw 0,252(1)
	lis 9,_12EAGLInternal.EAGLMalloc@ha
	stw 3,136(1)
	lwz 0,_12EAGLInternal.EAGLMalloc@l(9)
	li 3,1072
	stw 4,140(1)
	li 4,0
	mtlr 0
	blrl
	stw 3,148(1)
	li 0,0
	lwz 7,136(1)
	stw 0,1068(3)
	lwz 6,148(1)
	stw 0,28(6)
	stw 7,1064(6)
	stw 0,0(6)
	stw 0,8(6)
	stw 0,12(6)
	stw 0,16(6)
	stw 0,20(6)
	stw 0,24(6)
	stw 0,1056(6)
	stw 0,1060(6)
	lwz 8,16(7)
	stw 8,152(1)
	stw 8,28(6)
	lwz 18,152(1)
	lwz 10,24(8)
	lwz 0,36(18)
	lwz 9,32(18)
	rlwinm 4,10,0,0xffff
	lwz 11,20(8)
	rlwinm 7,0,0,0xffff
	lwz 8,28(8)
	rlwinm 5,9,0,0xffff
	rlwinm 27,7,8,16,23
	rlwinm 3,11,0,0xffff
	rlwinm 6,8,0,0xffff
	rlwinm 30,5,8,16,23
	srwi 7,7,8
	rlwinm 24,3,8,16,23
	rlwinm 26,4,8,16,23
	srwi 8,8,16
	srwi 9,9,16
	srwi 5,5,8
	or 27,27,7
	lwz 31,152(1)
	rlwinm 25,6,8,16,23
	srwi 0,0,16
	srwi 3,3,8
	srwi 4,4,8
	or 30,30,5
	rlwinm 28,8,8,16,23
	rlwinm 7,9,8,16,23
	lhz 23,16(18)
	lhz 22,18(18)
	srwi 11,11,16
	srwi 10,10,16
	srwi 6,6,8
	or 24,24,3
	or 26,26,4
	rlwinm 5,0,8,16,23
	srwi 8,8,8
	srwi 9,9,8
	lhz 20,42(31)
	lhz 21,44(31)
	or 7,7,9
	lhz 18,40(18)
	or 25,25,6
	lhz 4,46(31)
	rlwinm 3,11,8,16,23
	rlwinm 29,10,8,16,23
	srwi 0,0,8
	or 28,28,8
	slwi 30,30,16
	or 31,7,30
	srwi 11,11,8
	srwi 10,10,8
	or 5,5,0
	rlwinm 8,23,8,16,23
	rlwinm 6,22,8,16,23
	lwz 7,152(1)
	or 3,3,11
	or 29,29,10
	srwi 9,18,8
	rlwinm 0,18,8,16,23
	srwi 23,23,8
	srwi 22,22,8
	or 0,0,9
	rlwinm 11,20,8,16,23
	rlwinm 10,21,8,16,23
	or 8,8,23
	slwi 24,24,16
	or 6,6,22
	sth 8,16(7)
	rlwinm 9,4,8,16,23
	sth 6,18(7)
	slwi 26,26,16
	slwi 25,25,16
	slwi 27,27,16
	srwi 20,20,8
	srwi 21,21,8
	or 3,3,24
	stw 3,20(7)
	or 11,11,20
	or 10,10,21
	or 29,29,26
	or 28,28,25
	or 5,5,27
	srwi 4,4,8
	sth 0,40(7)
	sth 11,42(7)
	or 9,9,4
	sth 10,44(7)
	stw 29,24(7)
	stw 28,28(7)
	stw 5,36(7)
	stw 31,32(7)
	sth 9,46(7)
	lhz 0,48(7)
	lhz 9,50(7)
	rlwinm 10,0,8,16,23
	lwz 8,136(1)
	rlwinm 11,9,8,16,23
	srwi 0,0,8
	srwi 9,9,8
	or 10,10,0
	or 11,11,9
	sth 10,48(7)
	sth 11,50(7)
	lwz 0,20(8)
	cmplw 7,31,0
	bc 4,28,.L161        # blge  cr7
	lwz 0,16(8)
	b .L273
.L161:
	lwz 9,136(1)
	lwz 7,24(9)
	cmpwi 0,7,0
	bc 12,2,.L163        # beq  cr0
	subf 0,0,31
	add 7,7,0
	stw 7,156(1)
	b .L162
.L163:
	bc 4,29,.L164        # blle  cr7
	li 11,0
	stw 11,156(1)
	b .L162
.L164:
	lwz 18,136(1)
	lwz 0,16(18)
.L273:
	add 0,0,31
	stw 0,156(1)
.L162:
	lwz 20,148(1)
	li 0,0
	lwz 23,156(1)
	li 25,0
	stw 0,20(20)
	addi 31,20,32
	stw 23,24(20)
	stw 25,144(1)
	stw 31,172(1)
	lwz 6,152(1)
	lhz 0,48(6)
	cmpw 0,25,0
	bc 4,0,.L166        # bge  cr0
	lwz 31,156(1)
.L168:
	lwz 6,12(31)
	lwz 7,16(31)
	lwz 8,20(31)
	rlwinm 24,6,0,0xffff
	lwz 3,8(31)
	rlwinm 18,24,8,16,23
	lwz 0,36(31)
	rlwinm 25,7,0,0xffff
	rlwinm 26,8,0,0xffff
	mtlr 18
	lwz 5,0(31)
	rlwinm 18,26,8,16,23
	lwz 4,4(31)
	rlwinm 23,3,0,0xffff
	lwz 10,24(31)
	rlwinm 20,25,8,16,23
	lwz 11,28(31)
	rlwinm 30,0,0,0xffff
	lwz 9,32(31)
	rlwinm 12,23,8,16,23
	stw 18,160(1)
	srwi 25,25,8
	rlwinm 21,5,0,0xffff
	rlwinm 15,30,8,16,23
	srwi 23,23,8
	or 20,20,25
	lwz 25,160(1)
	rlwinm 19,21,8,16,23
	srwi 30,30,8
	or 12,12,23
	rlwinm 22,4,0,0xffff
	rlwinm 27,10,0,0xffff
	rlwinm 29,11,0,0xffff
	rlwinm 28,9,0,0xffff
	srwi 7,7,16
	srwi 21,21,8
	srwi 24,24,8
	mflr 23
	or 15,15,30
	srwi 26,26,8
	or 23,23,24
	or 26,25,26
	rlwinm 14,22,8,16,23
	rlwinm 18,27,8,16,23
	rlwinm 17,29,8,16,23
	rlwinm 16,28,8,16,23
	srwi 6,6,16
	or 19,19,21
	rlwinm 30,7,8,16,23
	stw 26,164(1)
	srwi 0,0,16
	srwi 22,22,8
	srwi 27,27,8
	srwi 29,29,8
	srwi 28,28,8
	mtlr 23
	rlwinm 21,6,8,16,23
	srwi 7,7,8
	srwi 5,5,16
	srwi 4,4,16
	srwi 3,3,16
	srwi 8,8,16
	srwi 10,10,16
	srwi 11,11,16
	srwi 9,9,16
	or 14,14,22
	or 18,18,27
	or 17,17,29
	or 16,16,28
	rlwinm 25,0,8,16,23
	srwi 6,6,8
	or 30,30,7
	lwz 7,164(1)
	rlwinm 24,5,8,16,23
	rlwinm 23,4,8,16,23
	rlwinm 22,3,8,16,23
	rlwinm 29,8,8,16,23
	rlwinm 28,10,8,16,23
	rlwinm 27,11,8,16,23
	rlwinm 26,9,8,16,23
	srwi 0,0,8
	or 21,21,6
	srwi 8,8,8
	srwi 9,9,8
	or 25,25,0
	srwi 5,5,8
	srwi 4,4,8
	srwi 3,3,8
	srwi 10,10,8
	srwi 11,11,8
	mflr 6
	or 29,29,8
	or 26,26,9
	slwi 0,19,16
	slwi 7,7,16
	or 24,24,5
	or 23,23,4
	or 22,22,3
	or 28,28,10
	or 27,27,11
	slwi 14,14,16
	slwi 12,12,16
	slwi 6,6,16
	slwi 20,20,16
	slwi 18,18,16
	slwi 17,17,16
	slwi 16,16,16
	slwi 15,15,16
	stw 7,168(1)
	or 9,30,20
	or 24,24,0
	or 23,23,14
	or 22,22,12
	or 21,21,6
	or 29,29,7
	or 28,28,18
	or 27,27,17
	or 26,26,16
	or 25,25,15
	stw 24,0(31)
	stw 23,4(31)
	stw 22,8(31)
	stw 21,12(31)
	stw 29,20(31)
	stw 28,24(31)
	stw 27,28(31)
	stw 26,32(31)
	stw 25,36(31)
	stw 9,16(31)
	lwz 8,136(1)
	lwz 0,20(8)
	cmplw 7,9,0
	bc 4,28,.L199        # blge  cr7
	lwz 0,16(8)
	b .L274
.L199:
	lwz 11,136(1)
	lwz 30,24(11)
	cmpwi 0,30,0
	bc 12,2,.L201        # beq  cr0
	subf 0,0,9
	add 0,30,0
	b .L200
.L201:
	bc 4,29,.L202        # blle  cr7
	li 0,0
	b .L200
.L202:
	lwz 18,136(1)
	lwz 0,16(18)
.L274:
	add 0,0,9
.L200:
	stw 0,16(31)
	addi 31,31,40
	lwz 20,144(1)
	lwz 23,152(1)
	addi 20,20,1
	stw 20,144(1)
	lhz 0,48(23)
	cmpw 0,20,0
	bc 12,0,.L168        # blt  cr0
.L166:
	lwz 25,152(1)
	li 31,0
	lhz 9,50(25)
	stw 31,144(1)
	mulli 9,9,40
	lhz 0,48(25)
	cmpw 0,31,0
	lwz 0,156(1)
	add 9,9,0
	lwz 22,16(9)
	bc 4,0,.L205        # bge  cr0
	lis 21,.LC16@ha
	mr 31,0
.L207:
	lwz 9,4(31)
	cmpwi 0,9,8
	bc 12,2,.L227        # beq  cr0
	cmplwi 0,9,8
	bc 12,1,.L237        # blgt  cr0
	cmpwi 0,9,3
	bc 12,2,.L214        # beq  cr0
	cmplwi 0,9,3
	bc 12,1,.L238        # blgt  cr0
	cmplwi 0,9,1
	bc 4,1,.L206        # blle  cr0
	b .L211
.L238:
	cmpwi 0,9,5
	bc 12,2,.L224        # beq  cr0
	cmplwi 0,9,5
	bc 12,0,.L222        # bllt  cr0
	cmpwi 0,9,6
	bc 12,2,.L225        # beq  cr0
	b .L235
.L237:
	lis 0,0x7000
	ori 0,0,6
	cmplw 0,9,0
	bc 12,1,.L239        # blgt  cr0
	lis 0,0x7000
	ori 0,0,5
	cmplw 0,9,0
	bc 4,0,.L206        # blge  cr0
	cmpwi 0,9,10
	bc 12,2,.L229        # beq  cr0
	cmplwi 0,9,10
	bc 12,0,.L226        # bllt  cr0
	cmpwi 0,9,11
	bc 12,2,.L230        # beq  cr0
	b .L235
.L239:
	lis 0,0x7fff
	ori 0,0,62497
	cmplw 0,9,0
	bc 12,1,.L235        # blgt  cr0
	lis 0,0x7fff
	ori 0,0,62496
	cmplw 0,9,0
	bc 12,0,.L235        # bllt  cr0
	b .L206
.L211:
	lwz 9,24(31)
	lis 3,.LC12@ha
	lwz 6,156(1)
	la 3,.LC12@l(3)
	mulli 9,9,40
	lwz 4,0(31)
	add 4,22,4
	add 9,9,6
	lwz 0,16(9)
	stw 0,24(31)
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L206        # bne  cr0
	lwz 0,16(31)
	lwz 6,148(1)
	stw 0,20(6)
	lwz 9,20(31)
	cmpwi 0,9,0
	bc 4,0,.L213        # bge  cr0
	addi 9,9,15
.L213:
	lwz 7,148(1)
	srawi 0,9,4
	stw 0,16(7)
	b .L206
.L214:
	lwz 4,0(31)
	lis 3,.LC13@ha
	la 3,.LC13@l(3)
	add 4,22,4
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L206        # bne  cr0
	lwz 0,16(31)
	lwz 6,148(1)
	mr 28,0
	stw 0,8(6)
	lwz 26,20(31)
	cmpwi 0,26,0
	bc 4,1,.L206        # ble  cr0
	lis 9,.LC14@ha
	li 23,0
	la 25,.LC14@l(9)
	li 24,127
.L218:
	mr 3,28
	bl strlen
	lbz 0,0(28)
	mr 27,3
	cmpwi 0,0,95
	bc 4,2,.L219        # bne  cr0
	lbz 0,1(28)
	cmpwi 0,0,95
	bc 4,2,.L219        # bne  cr0
	addi 29,28,2
	mr 4,25
	mr 3,29
	bl strstr
	mr. 30,3
	bc 12,2,.L219        # beq  cr0
	stb 23,0(30)
	mr 4,29
	addi 3,1,8
	bl strcpy
	mr 3,25
	bl strlen
	add 29,30,3
	mr 3,29
	bl strlen
	addi 30,3,1
	mr 4,29
	mr 3,28
	mr 5,30
	bl memmove
	add 29,28,30
	stbx 24,28,30
	addi 3,29,1
	addi 4,1,8
	bl strcpy
.L219:
	addi 9,26,-1
	addi 0,27,1
	add 28,28,0
	subf. 26,27,9
	bc 12,1,.L218        # bgt  cr0
	b .L206
.L222:
	lwz 0,20(31)
	cmpwi 0,0,0
	bc 12,2,.L206        # beq  cr0
	lis 4,.LC15@ha
	li 3,0
	la 4,.LC15@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L206
.L224:
.L225:
	li 3,0
	la 4,.LC16@l(21)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L206
.L226:
	lwz 9,28(31)
	lwz 0,156(1)
	mulli 9,9,40
	lwz 11,24(31)
	mulli 11,11,40
	add 9,9,0
	lwz 10,16(9)
	add 11,11,0
	stw 10,28(31)
	lwz 0,16(11)
	stw 0,24(31)
	b .L206
.L227:
	lwz 0,20(31)
	cmpwi 0,0,0
	bc 12,2,.L206        # beq  cr0
	lis 4,.LC17@ha
	li 3,0
	la 4,.LC17@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L206
.L229:
	lis 4,.LC18@ha
	li 3,0
	la 4,.LC18@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L206
.L230:
	lis 4,.LC19@ha
	li 3,0
	la 4,.LC19@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L206
.L235:
	lis 4,.LC20@ha
	lwz 5,4(31)
	lwz 6,144(1)
	la 4,.LC20@l(4)
	li 3,0
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L206:
	lwz 6,152(1)
	addi 31,31,40
	lwz 7,144(1)
	lhz 0,48(6)
	addi 7,7,1
	stw 7,144(1)
	cmpw 0,7,0
	bc 12,0,.L207        # blt  cr0
.L205:
	lwz 8,148(1)
	lwz 0,20(8)
	cmpwi 0,0,0
	bc 4,2,.L241        # bne  cr0
	lis 4,.LC21@ha
	li 3,0
	la 4,.LC21@l(4)
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L241:
	lwz 7,140(1)
	li 11,256
	lwz 6,148(1)
	mtctr 11
	li 0,-1
	stw 7,1068(6)
	lwz 8,172(1)
	addi 9,8,1020
.L272:
	stw 0,0(9)
	addi 9,9,-4
	bdnz .L272
	lwz 18,148(1)
	lis 30,_12EAGLInternal.EAGLMalloc@ha
	lwz 11,_12EAGLInternal.EAGLMalloc@l(30)
	lis 4,.LC22@ha
	lwz 3,16(18)
	la 4,.LC22@l(4)
	mtlr 11
	li 20,0
	slwi 3,3,2
	stw 20,144(1)
	blrl
	lwz 0,16(18)
	lis 4,.LC23@ha
	lwz 9,_12EAGLInternal.EAGLMalloc@l(30)
	la 4,.LC23@l(4)
	stw 3,1056(18)
	slwi 3,0,2
	mtlr 9
	blrl
	lwz 0,16(18)
	stw 3,1060(18)
	cmpw 0,20,0
	bc 4,0,.L248        # bge  cr0
	lwz 27,172(1)
	li 24,1
	li 25,0
.L250:
	lwz 6,148(1)
	li 31,0
	lwz 7,144(1)
	lwz 30,20(6)
	slwi 3,7,4
	addi 26,7,1
	lwzx 11,3,30
	add 4,3,30
	slwi 29,7,2
	mr 28,3
	rlwinm 0,11,0,0xffff
	srwi 11,11,16
	rlwinm 10,0,8,16,23
	srwi 0,0,8
	rlwinm 9,11,8,16,23
	or 10,10,0
	srwi 11,11,8
	slwi 10,10,16
	or 9,9,11
	or 9,9,10
	stwx 9,3,30
	lwz 0,4(4)
	lwz 9,8(4)
	rlwinm 10,0,0,0xffff
	lhz 5,14(4)
	rlwinm 7,10,8,16,23
	srwi 0,0,16
	srwi 10,10,8
	rlwinm 11,9,0,0xffff
	or 7,7,10
	rlwinm 6,11,8,16,23
	rlwinm 10,0,8,16,23
	srwi 9,9,16
	srwi 0,0,8
	srwi 11,11,8
	or 10,10,0
	rlwinm 8,9,8,16,23
	rlwinm 0,5,8,16,23
	or 6,6,11
	srwi 9,9,8
	slwi 7,7,16
	srwi 5,5,8
	or 8,8,9
	or 0,0,5
	slwi 6,6,16
	or 10,10,7
	sth 0,14(4)
	stw 10,4(4)
	or 8,8,6
	stw 8,8(4)
	lwz 8,148(1)
	lwzx 9,3,30
	lwz 11,8(8)
	lbzx 0,11,9
	add 11,11,9
	cmpwi 0,0,0
	bc 12,2,.L265        # beq  cr0
.L263:
	lbz 0,0(11)
	slwi 9,31,4
	addi 11,11,1
	extsb 0,0
	add 31,9,0
	andis. 9,31,0xf000
	bc 12,2,.L264        # beq  cr0
	srwi 0,9,24
	xor 31,31,0
.L264:
	lbz 0,0(11)
	andc 31,31,9
	cmpwi 0,0,0
	bc 4,2,.L263        # bne  cr0
.L265:
	lwz 11,148(1)
	rlwinm 10,31,2,22,29
	lwzx 0,27,10
	lwz 9,1056(11)
	add 11,28,30
	stwx 0,29,9
	lwz 18,144(1)
	stwx 18,27,10
	lhz 3,14(11)
	cmpwi 0,3,0
	bc 12,2,.L267        # beq  cr0
	lwz 20,152(1)
	lhz 0,48(20)
	cmplw 0,3,0
	bc 4,0,.L267        # blge  cr0
	lwz 23,148(1)
	lwz 9,1060(23)
	stwx 24,29,9
	b .L249
.L267:
	lwz 31,148(1)
	lwz 9,1060(31)
	stwx 25,29,9
.L249:
	lwz 6,148(1)
	lwz 0,16(6)
	stw 26,144(1)
	cmpw 0,26,0
	bc 12,0,.L250        # blt  cr0
.L248:
	lis 9,_Q24EAGL6Loader.gOpenObjects@ha
	lwz 7,148(1)
	lwz 9,_Q24EAGL6Loader.gOpenObjects@l(9)
	stw 9,0(7)
	cmpwi 0,9,0
	bc 12,2,.L270        # beq  cr0
	stw 7,4(9)
.L270:
	lwz 8,148(1)
	li 0,0
	lis 9,_Q24EAGL6Loader.gOpenObjects@ha
	stw 0,4(8)
	stw 8,_Q24EAGL6Loader.gOpenObjects@l(9)
	lwz 9,136(1)
	stw 8,0(9)
	lwz 0,252(1)
	mtlr 0
	lmw 14,176(1)
	la 1,248(1)
	blr
.Lfe3:
	.size	 Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv,.Lfe3-Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv
	.section	".rodata"
	.align 2
.LC24:
	.string	"DynamicLoader::GetAddr() -- INTERNAL ERROR: Bad i value %d (chain size %d)!\n"
	.section	".text"
	.align 2
	.globl GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv
	.type	 GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv,@function
GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv:
.L_fGetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv_s:
	stwu 1,-64(1)
	mflr 0
	stmw 21,20(1)
	stw 0,68(1)
	mr 24,6
	li 0,0
	stw 0,0(24)
	mr 22,3
	mr 23,4
	mr 26,5
	lwz 27,0(22)
	cmpwi 0,27,0
	bc 4,2,.L314        # bne  cr0
	b .L332
.L335:
	lwz 0,4(10)
	li 3,1
	stw 0,0(24)
	b .L334
.L336:
	mulli 9,11,40
	lwz 10,4(10)
	lwz 11,24(27)
	li 3,1
	add 9,9,11
	lwz 0,16(9)
	add 0,0,10
	stw 0,0(24)
	b .L334
.L314:
	lbz 0,0(26)
	mr 10,26
	lwz 25,20(27)
	li 9,0
	cmpwi 0,0,0
	addi 5,27,32
	bc 12,2,.L319        # beq  cr0
.L317:
	lbz 0,0(10)
	slwi 9,9,4
	addi 10,10,1
	extsb 0,0
	add 9,9,0
	andis. 11,9,0xf000
	bc 12,2,.L318        # beq  cr0
	srwi 0,11,24
	xor 9,9,0
.L318:
	lbz 0,0(10)
	andc 9,9,11
	cmpwi 0,0,0
	bc 4,2,.L317        # bne  cr0
.L319:
	rlwinm 0,9,2,22,29
	lwzx 29,5,0
	cmpwi 0,29,-1
	bc 12,2,.L322        # beq  cr0
	lis 21,.LC24@ha
.L323:
	lwz 6,16(27)
	cmplw 0,29,6
	bc 4,1,.L324        # blle  cr0
	li 3,0
	la 4,.LC24@l(21)
	mr 5,29
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
	b .L325
.L324:
	slwi 28,29,4
	lwz 0,8(27)
	lwzx 9,28,25
	mr 3,26
	add 31,0,9
	bl strlen
	add 9,31,3
	lbz 0,1(9)
	addi 30,9,2
	cmpwi 0,0,127
	bc 12,2,.L326        # beq  cr0
	mr 30,9
.L326:
	mr 4,31
	mr 3,26
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L325        # bne  cr0
	mr 4,30
	mr 3,23
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L325        # bne  cr0
	add 10,28,25
	lbz 0,13(10)
	lhz 11,14(10)
	cmpwi 0,0,1
	bc 12,2,.L335        # beq  cr0
	cmpwi 0,11,0
	bc 4,1,.L325        # ble  cr0
	lwz 9,28(27)
	lhz 0,48(9)
	cmpw 0,11,0
	bc 12,0,.L336        # blt  cr0
.L325:
	lwz 11,1056(27)
	slwi 9,29,2
	lwzx 29,9,11
	cmpwi 0,29,-1
	bc 4,2,.L323        # bne  cr0
.L322:
	lwz 9,28(22)
	cmpwi 0,9,0
	bc 12,2,.L332        # beq  cr0
	mr 3,26
	addi 4,1,8
	mtlr 9
	li 0,0
	stw 0,8(1)
	blrl
	lwz 0,8(1)
	stw 3,0(24)
	cmpwi 0,0,0
	li 3,1
	bc 4,2,.L334        # bne  cr0
.L332:
	li 3,0
.L334:
	lwz 0,68(1)
	mtlr 0
	lmw 21,20(1)
	la 1,64(1)
	blr
.Lfe4:
	.size	 GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv,.Lfe4-GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv
	.align 2
	.globl GetSymbol__CQ24EAGL13DynamicLoaderi
	.type	 GetSymbol__CQ24EAGL13DynamicLoaderi,@function
GetSymbol__CQ24EAGL13DynamicLoaderi:
.L_fGetSymbol__CQ24EAGL13DynamicLoaderi_s:
	stwu 1,-48(1)
	mflr 0
	stmw 26,24(1)
	stw 0,52(1)
	li 10,0
	lwz 28,0(4)
	addi 9,1,8
	stw 10,8(1)
	stw 10,8(9)
	mr 26,9
	mr 31,3
	stw 10,8(1)
	cmpwi 0,28,0
	stw 10,16(1)
	bc 4,2,.L340        # bne  cr0
	lwz 0,12(26)
	lwz 9,4(26)
	lwz 11,8(26)
	stw 28,0(31)
	b .L348
.L340:
	lwz 27,20(28)
	cmpwi 0,5,0
	bc 12,0,.L342        # blt  cr0
	lwz 0,16(28)
	cmpw 0,5,0
	bc 12,0,.L341        # blt  cr0
.L342:
	lwz 0,12(26)
	lwz 9,4(26)
	lwz 11,8(26)
	stw 10,0(31)
.L348:
	stw 9,4(31)
	stw 11,8(31)
	stw 0,12(31)
	b .L337
.L341:
	slwi 29,5,4
	lwz 3,8(28)
	lwzx 0,29,27
	add 3,3,0
	stw 3,8(1)
	lwzx 0,29,27
	lwz 30,8(28)
	add 30,30,0
	bl strlen
	add 30,30,3
	addi 9,30,1
	stw 9,12(1)
	lbz 0,1(30)
	cmpwi 0,0,127
	bc 4,2,.L343        # bne  cr0
	addi 0,9,1
	stw 0,12(1)
	b .L344
.L343:
	stw 30,12(1)
.L344:
	add 5,29,27
	lbz 9,13(5)
	addi 9,9,-2
	subfic 9,9,3
	subfe 9,9,9
	neg 9,9
	stw 9,20(1)
	lbz 0,13(5)
	lhz 11,14(5)
	cmpwi 0,0,1
	bc 4,2,.L345        # bne  cr0
	lwz 0,4(5)
	b .L349
.L345:
	cmpwi 0,11,0
	bc 4,1,.L346        # ble  cr0
	lwz 9,28(28)
	lhz 0,48(9)
	cmpw 0,11,0
	bc 4,0,.L346        # bge  cr0
	mulli 9,11,40
	lwz 10,4(5)
	lwz 11,24(28)
	add 9,9,11
	lwz 0,16(9)
	add 0,0,10
.L349:
	stw 0,16(1)
.L346:
	lwz 10,12(26)
	lwz 0,8(1)
	lwz 9,4(26)
	lwz 11,8(26)
	stw 0,0(31)
	stw 9,4(31)
	stw 11,8(31)
	stw 10,12(31)
.L337:
	mr 3,31
	lwz 0,52(1)
	mtlr 0
	lmw 26,24(1)
	la 1,48(1)
	blr
.Lfe5:
	.size	 GetSymbol__CQ24EAGL13DynamicLoaderi,.Lfe5-GetSymbol__CQ24EAGL13DynamicLoaderi
	.section	".rodata"
	.align 2
.LC25:
	.string	"dlsym: Internal error. Bad j value %d (chain size %d)!\n"
	.section	".text"
	.align 2
	.globl dlsym__FPvPCc
	.type	 dlsym__FPvPCc,@function
dlsym__FPvPCc:
.L_fdlsym__FPvPCc_s:
	stwu 1,-32(1)
	mflr 0
	stmw 26,8(1)
	stw 0,36(1)
	mr 27,4
	mr 30,3
	lbz 0,0(27)
	mr 10,27
	lwz 28,20(30)
	li 9,0
	cmpwi 0,0,0
	bc 12,2,.L380        # beq  cr0
.L378:
	lbz 0,0(10)
	slwi 9,9,4
	addi 10,10,1
	extsb 0,0
	add 9,9,0
	andis. 11,9,0xf000
	bc 12,2,.L379        # beq  cr0
	srwi 0,11,24
	xor 9,9,0
.L379:
	lbz 0,0(10)
	andc 9,9,11
	cmpwi 0,0,0
	bc 4,2,.L378        # bne  cr0
.L380:
	rlwinm 0,9,2,22,29
	addi 9,30,32
	lwzx 31,9,0
	cmpwi 0,31,-1
	bc 12,2,.L383        # beq  cr0
	lis 26,.LC25@ha
.L384:
	lwz 6,16(30)
	cmplw 0,31,6
	bc 4,1,.L385        # blle  cr0
	li 3,0
	la 4,.LC25@l(26)
	mr 5,31
	crxor 6,6,6
	bl PrintMessage__4EAGLiPCce
.L385:
	lwz 11,1060(30)
	slwi 9,31,2
	mr 29,9
	lwzx 0,9,11
	cmpwi 0,0,0
	bc 12,2,.L386        # beq  cr0
	slwi 0,31,4
	lwz 9,8(30)
	lwzx 4,28,0
	add 31,0,28
	mr 3,27
	add 4,9,4
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L386        # bne  cr0
	lhz 11,14(31)
	cmpwi 0,11,0
	bc 4,1,.L386        # ble  cr0
	lwz 9,28(30)
	lhz 0,48(9)
	cmpw 0,11,0
	bc 4,0,.L386        # bge  cr0
	mulli 9,11,40
	lwz 0,24(30)
	lwz 11,4(31)
	add 9,9,0
	lwz 3,16(9)
	add 3,3,11
	b .L390
.L386:
	lwz 9,1056(30)
	lwzx 31,29,9
	cmpwi 0,31,-1
	bc 4,2,.L384        # bne  cr0
.L383:
	li 3,0
.L390:
	lwz 0,36(1)
	mtlr 0
	lmw 26,8(1)
	la 1,32(1)
	blr
.Lfe6:
	.size	 dlsym__FPvPCc,.Lfe6-dlsym__FPvPCc
	.globl _Q24EAGL13DynamicLoader.gSymbolPool
	.lcomm	_Q24EAGL13DynamicLoader.gSymbolPool,20,4
	.globl _Q24EAGL13DynamicLoader.gConsPool
	.lcomm	_Q24EAGL13DynamicLoader.gConsPool,40,4
	.globl _Q24EAGL13DynamicLoader.gRuntimeAllocConsPool
	.lcomm	_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool,40,4
	.align 2
	.type	 __static_initialization_and_destruction_0,@function
__static_initialization_and_destruction_0:
.L_f__static_initialization_and_destruction_0_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	li 0,0
	ori 0,0,65535
	cmpw 0,4,0
	bc 4,2,.L400        # bne  cr0
	cmpwi 0,3,0
	bc 12,2,.L401        # beq  cr0
	lis 3,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(3)
	bl __Q24EAGL10SymbolPool
	lis 30,_Q24EAGL13DynamicLoader.gConsPool@ha
	la 30,_Q24EAGL13DynamicLoader.gConsPool@l(30)
	mr 3,30
	bl __Q24EAGL10SymbolPool
	addi 3,30,20
	bl __Q24EAGL10SymbolPool
	lis 30,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@ha
	la 30,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@l(30)
	mr 3,30
	bl __Q24EAGL10SymbolPool
	addi 3,30,20
	bl __Q24EAGL10SymbolPool
	b .L400
.L401:
	lis 3,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@ha
	li 4,2
	la 3,_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool@l(3)
	bl _._Q24EAGL27RuntimeAllocConstructorPool
	lis 3,_Q24EAGL13DynamicLoader.gConsPool@ha
	li 4,2
	la 3,_Q24EAGL13DynamicLoader.gConsPool@l(3)
	bl _._Q24EAGL15ConstructorPool
	lis 3,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	li 4,2
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(3)
	bl _._Q24EAGL10SymbolPool
.L400:
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe7:
	.size	 __static_initialization_and_destruction_0,.Lfe7-__static_initialization_and_destruction_0
	.align 2
	.globl __Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv
	.type	 __Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv,@function
__Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv:
.L_f__Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	mr 30,3
	li 0,0
	stw 4,16(30)
	mr 4,6
	stw 5,20(30)
	stw 0,44(30)
	stw 0,0(30)
	stw 0,4(30)
	stw 0,8(30)
	stw 0,12(30)
	stw 0,24(30)
	stw 6,28(30)
	stw 0,32(30)
	stw 0,36(30)
	stw 0,40(30)
	bl Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv
	mr 3,30
	bl Resolve__Q24EAGL13DynamicLoader
	mr 3,30
	bl DoVersionCheck__Q24EAGL13DynamicLoader
	mr 3,30
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe8:
	.size	 __Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv,.Lfe8-__Q24EAGL13DynamicLoaderPvUiPFPCcRb_Pv
	.align 2
	.globl __Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv
	.type	 __Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv,@function
__Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv:
.L_f__Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	mr 31,3
	li 0,0
	stw 4,16(31)
	mr 30,7
	stw 5,20(31)
	mr 4,8
	stw 6,24(31)
	stw 0,44(31)
	stw 0,0(31)
	stw 0,4(31)
	stw 0,8(31)
	stw 0,12(31)
	stw 8,28(31)
	stw 0,32(31)
	stw 0,36(31)
	stw 0,40(31)
	bl Initialize__Q24EAGL13DynamicLoaderPFPCcRb_Pv
	cmpwi 0,30,0
	bc 4,2,.L31        # bne  cr0
	mr 3,31
	bl Resolve__Q24EAGL13DynamicLoader
.L31:
	mr 3,31
	bl DoVersionCheck__Q24EAGL13DynamicLoader
	mr 3,31
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe9:
	.size	 __Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv,.Lfe9-__Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv
	.align 2
	.globl DoVersionCheck__Q24EAGL13DynamicLoader
	.type	 DoVersionCheck__Q24EAGL13DynamicLoader,@function
DoVersionCheck__Q24EAGL13DynamicLoader:
.L_fDoVersionCheck__Q24EAGL13DynamicLoader_s:
	li 3,1
	blr
.Lfe10:
	.size	 DoVersionCheck__Q24EAGL13DynamicLoader,.Lfe10-DoVersionCheck__Q24EAGL13DynamicLoader
	.align 2
	.globl _._Q24EAGL13DynamicLoader
	.type	 _._Q24EAGL13DynamicLoader,@function
_._Q24EAGL13DynamicLoader:
.L_f_._Q24EAGL13DynamicLoader_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	mr 31,3
	mr 30,4
	bl Release__Q24EAGL13DynamicLoader
	mr 3,31
	bl RunDestructors__Q24EAGL13DynamicLoader
	lwz 3,40(31)
	cmpwi 0,3,0
	bc 12,2,.L278        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,36(31)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	mtlr 0
	blrl
.L278:
	li 0,0
	andi. 9,30,1
	stw 0,40(31)
	bc 12,2,.L280        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	mr 3,31
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	li 4,48
	mtlr 0
	blrl
.L280:
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe11:
	.size	 _._Q24EAGL13DynamicLoader,.Lfe11-_._Q24EAGL13DynamicLoader
	.align 2
	.globl dlclose__FPv
	.type	 dlclose__FPv,@function
dlclose__FPv:
.L_fdlclose__FPv_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	li 30,1
	mr. 31,3
	bc 12,2,.L283        # beq  cr0
	lwz 9,4(31)
	cmpwi 0,9,0
	bc 12,2,.L284        # beq  cr0
	lwz 0,0(31)
	stw 0,0(9)
	b .L285
.L284:
	lwz 0,0(31)
	lis 9,_Q24EAGL6Loader.gOpenObjects@ha
	stw 0,_Q24EAGL6Loader.gOpenObjects@l(9)
.L285:
	lwz 9,0(31)
	cmpwi 0,9,0
	bc 12,2,.L286        # beq  cr0
	lwz 0,4(31)
	stw 0,4(9)
.L286:
	lwz 3,1056(31)
	cmpwi 0,3,0
	bc 12,2,.L287        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,16(31)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	slwi 4,4,2
	mtlr 0
	blrl
.L287:
	lwz 3,1060(31)
	cmpwi 0,3,0
	bc 12,2,.L288        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,16(31)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	slwi 4,4,2
	mtlr 0
	blrl
.L288:
	lis 9,_12EAGLInternal.EAGLFree@ha
	mr 3,31
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	li 4,1072
	li 30,0
	mtlr 0
	blrl
.L283:
	mr 3,30
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe12:
	.size	 dlclose__FPv,.Lfe12-dlclose__FPv
	.align 2
	.globl Release__Q24EAGL13DynamicLoader
	.type	 Release__Q24EAGL13DynamicLoader,@function
Release__Q24EAGL13DynamicLoader:
.L_fRelease__Q24EAGL13DynamicLoader_s:
	stwu 1,-16(1)
	mflr 0
	stmw 30,8(1)
	stw 0,20(1)
	mr 31,3
	lwz 30,0(31)
	cmpwi 0,30,0
	bc 12,2,.L290        # beq  cr0
	lwz 9,4(30)
	cmpwi 0,9,0
	bc 12,2,.L292        # beq  cr0
	lwz 0,0(30)
	stw 0,0(9)
	b .L293
.L292:
	lwz 0,0(30)
	lis 9,_Q24EAGL6Loader.gOpenObjects@ha
	stw 0,_Q24EAGL6Loader.gOpenObjects@l(9)
.L293:
	lwz 9,0(30)
	cmpwi 0,9,0
	bc 12,2,.L294        # beq  cr0
	lwz 0,4(30)
	stw 0,4(9)
.L294:
	lwz 3,1056(30)
	cmpwi 0,3,0
	bc 12,2,.L295        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,16(30)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	slwi 4,4,2
	mtlr 0
	blrl
.L295:
	lwz 3,1060(30)
	cmpwi 0,3,0
	bc 12,2,.L296        # beq  cr0
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,16(30)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	slwi 4,4,2
	mtlr 0
	blrl
.L296:
	lis 9,_12EAGLInternal.EAGLFree@ha
	mr 3,30
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	li 4,1072
	li 30,0
	mtlr 0
	blrl
	stw 30,0(31)
.L290:
	li 0,0
	stw 0,44(31)
	lwz 0,20(1)
	mtlr 0
	lmw 30,8(1)
	la 1,16(1)
	blr
.Lfe13:
	.size	 Release__Q24EAGL13DynamicLoader,.Lfe13-Release__Q24EAGL13DynamicLoader
	.align 2
	.globl RunDestructors__Q24EAGL13DynamicLoader
	.type	 RunDestructors__Q24EAGL13DynamicLoader,@function
RunDestructors__Q24EAGL13DynamicLoader:
.L_fRunDestructors__Q24EAGL13DynamicLoader_s:
	stwu 1,-24(1)
	mflr 0
	stmw 28,8(1)
	stw 0,28(1)
	mr 29,3
	lwz 0,8(29)
	cmpwi 0,0,0
	bc 12,2,.L299        # beq  cr0
	lwz 0,4(29)
	addic. 30,0,-1
	bc 12,0,.L301        # blt  cr0
	slwi 31,30,3
.L303:
	lwz 9,8(29)
	lwzx 0,31,9
	add 11,31,9
	lwz 3,4(11)
	addi 31,31,-8
	mtlr 0
	blrl
	addic. 30,30,-1
	bc 4,0,.L303        # bge  cr0
.L301:
	lis 9,_12EAGLInternal.EAGLFree@ha
	lwz 4,4(29)
	lwz 0,_12EAGLInternal.EAGLFree@l(9)
	slwi 4,4,3
	lwz 3,8(29)
	mtlr 0
	blrl
	li 0,0
	stw 0,8(29)
.L299:
	lwz 31,12(29)
	cmpwi 0,31,0
	bc 12,2,.L306        # beq  cr0
	lis 28,_12EAGLInternal.EAGLFree@ha
.L307:
	lwz 9,0(31)
	lwz 3,4(31)
	lwz 4,8(31)
	mtlr 9
	lwz 30,12(31)
	blrl
	lwz 9,_12EAGLInternal.EAGLFree@l(28)
	mr 3,31
	li 4,16
	mtlr 9
	blrl
	mr. 31,30
	bc 4,2,.L307        # bne  cr0
.L306:
	li 0,0
	stw 0,12(29)
	lwz 0,28(1)
	mtlr 0
	lmw 28,8(1)
	la 1,24(1)
	blr
.Lfe14:
	.size	 RunDestructors__Q24EAGL13DynamicLoader,.Lfe14-RunDestructors__Q24EAGL13DynamicLoader
	.align 2
	.globl GetSymbolCount__CQ24EAGL13DynamicLoader
	.type	 GetSymbolCount__CQ24EAGL13DynamicLoader,@function
GetSymbolCount__CQ24EAGL13DynamicLoader:
.L_fGetSymbolCount__CQ24EAGL13DynamicLoader_s:
	lwz 3,0(3)
	cmpwi 0,3,0
	bc 12,2,.L310        # beq  cr0
	lwz 3,16(3)
	blr
.L310:
	li 3,0
	blr
.Lfe15:
	.size	 GetSymbolCount__CQ24EAGL13DynamicLoader,.Lfe15-GetSymbolCount__CQ24EAGL13DynamicLoader
	.align 2
	.globl GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol
	.type	 GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol,@function
GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol:
.L_fGetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol_s:
	stwu 1,-48(1)
	mflr 0
	stmw 27,28(1)
	stw 0,52(1)
	mr 29,3
	mr 27,4
	mr 31,5
	mr 30,6
	addi 28,1,8
	b .L351
.L356:
	addi 3,1,8
	mr 4,29
	bl GetSymbol__CQ24EAGL13DynamicLoaderi
	lwz 4,12(1)
	mr 3,27
	bl strcmp
	cmpwi 0,3,0
	bc 4,2,.L353        # bne  cr0
	lwz 0,8(1)
	li 3,1
	lwz 9,4(28)
	lwz 10,12(28)
	lwz 11,8(28)
	stw 10,12(30)
	stw 0,0(30)
	stw 9,4(30)
	stw 11,8(30)
	lwz 9,0(31)
	addi 9,9,1
	stw 9,0(31)
	b .L404
.L353:
	lwz 9,0(31)
	addi 9,9,1
	stw 9,0(31)
.L351:
	lwz 9,0(29)
	li 0,0
	cmpwi 0,9,0
	bc 12,2,.L354        # beq  cr0
	lwz 0,16(9)
.L354:
	lwz 5,0(31)
	cmpw 0,5,0
	bc 12,0,.L356        # blt  cr0
	li 3,0
.L404:
	lwz 0,52(1)
	mtlr 0
	lmw 27,28(1)
	la 1,48(1)
	blr
.Lfe16:
	.size	 GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol,.Lfe16-GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol
	.align 2
	.globl GetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv
	.type	 GetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv,@function
GetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv:
.L_fGetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv_s:
	stwu 1,-64(1)
	mflr 0
	stmw 27,44(1)
	stw 0,68(1)
	li 0,0
	addi 29,1,8
	stw 0,8(1)
	mr 30,3
	mr 28,4
	mr 31,5
	mr 27,6
	stw 0,8(29)
	b .L363
.L365:
	addi 3,1,24
	mr 4,30
	bl GetSymbol__CQ24EAGL13DynamicLoaderi
	lwz 4,28(1)
	mr 3,28
	bl strcmp
	cmpwi 0,3,0
	bc 12,2,.L406        # beq  cr0
	lwz 9,0(31)
	addi 9,9,1
	stw 9,0(31)
.L363:
	lwz 9,0(30)
	li 0,0
	cmpwi 0,9,0
	bc 12,2,.L369        # beq  cr0
	lwz 0,16(9)
.L369:
	lwz 5,0(31)
	cmpw 0,5,0
	bc 12,0,.L365        # blt  cr0
	li 7,0
.L367:
	cmpwi 0,7,0
	bc 4,2,.L362        # bne  cr0
	li 3,0
	b .L405
.L406:
	lwz 9,0(31)
	li 7,1
	lwz 10,24(1)
	lwz 8,28(1)
	addi 9,9,1
	lwz 11,32(1)
	lwz 0,36(1)
	stw 9,0(31)
	stw 0,12(29)
	stw 10,0(29)
	stw 8,4(29)
	stw 11,8(29)
	b .L367
.L362:
	lwz 0,16(1)
	li 3,1
	stw 0,0(27)
.L405:
	lwz 0,68(1)
	mtlr 0
	lmw 27,44(1)
	la 1,64(1)
	blr
.Lfe17:
	.size	 GetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv,.Lfe17-GetNextAddr__CQ24EAGL13DynamicLoaderPCcRiRPv
	.align 2
	.globl AddSymbol__Q24EAGL13DynamicLoaderPCcPv
	.type	 AddSymbol__Q24EAGL13DynamicLoaderPCcPv,@function
AddSymbol__Q24EAGL13DynamicLoaderPCcPv:
.L_fAddSymbol__Q24EAGL13DynamicLoaderPCcPv_s:
	stwu 1,-8(1)
	mflr 0
	stw 0,12(1)
	mr 5,4
	lis 9,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	mr 4,3
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(9)
	bl AddSymbol__Q24EAGL10SymbolPoolPCcPv
	lwz 0,12(1)
	mtlr 0
	la 1,8(1)
	blr
.Lfe18:
	.size	 AddSymbol__Q24EAGL13DynamicLoaderPCcPv,.Lfe18-AddSymbol__Q24EAGL13DynamicLoaderPCcPv
	.align 2
	.globl RemoveSymbol__Q24EAGL13DynamicLoaderPCc
	.type	 RemoveSymbol__Q24EAGL13DynamicLoaderPCc,@function
RemoveSymbol__Q24EAGL13DynamicLoaderPCc:
.L_fRemoveSymbol__Q24EAGL13DynamicLoaderPCc_s:
	stwu 1,-8(1)
	mflr 0
	stw 0,12(1)
	mr 4,3
	lis 3,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(3)
	bl RemoveSymbol__Q24EAGL10SymbolPoolPCc
	lwz 0,12(1)
	mtlr 0
	la 1,8(1)
	blr
.Lfe19:
	.size	 RemoveSymbol__Q24EAGL13DynamicLoaderPCc,.Lfe19-RemoveSymbol__Q24EAGL13DynamicLoaderPCc
	.align 2
	.globl SearchSymbol__Q24EAGL13DynamicLoaderPCcRb
	.type	 SearchSymbol__Q24EAGL13DynamicLoaderPCcRb,@function
SearchSymbol__Q24EAGL13DynamicLoaderPCcRb:
.L_fSearchSymbol__Q24EAGL13DynamicLoaderPCcRb_s:
	stwu 1,-8(1)
	mflr 0
	stw 0,12(1)
	mr 5,4
	lis 9,_Q24EAGL13DynamicLoader.gSymbolPool@ha
	mr 4,3
	la 3,_Q24EAGL13DynamicLoader.gSymbolPool@l(9)
	bl Search__Q24EAGL10SymbolPoolPCcRb
	lwz 0,12(1)
	mtlr 0
	la 1,8(1)
	blr
.Lfe20:
	.size	 SearchSymbol__Q24EAGL13DynamicLoaderPCcRb,.Lfe20-SearchSymbol__Q24EAGL13DynamicLoaderPCcRb
	.section	".rodata"
	.align 2
	.type	 kRuntimeAlloc,@object
	.size	 kRuntimeAlloc,16
kRuntimeAlloc:
	.string	"RUNTIME_ALLOC::"
	.section	".text"
	.align 2
	.type	 _GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader,@function
_GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader:
.L_f_GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader_s:
	stwu 1,-8(1)
	mflr 0
	stw 0,12(1)
	li 4,0
	li 3,1
	ori 4,4,65535
	bl __static_initialization_and_destruction_0
	lwz 0,12(1)
	mtlr 0
	la 1,8(1)
	blr
.Lfe21:
	.size	 _GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader,.Lfe21-_GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader
.section	.ctors
	.long	 _GLOBAL_.I.RunConstructors__Q24EAGL13DynamicLoader
	.section	".text"
	.align 2
	.type	 _GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader,@function
_GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader:
.L_f_GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader_s:
	stwu 1,-8(1)
	mflr 0
	stw 0,12(1)
	li 4,0
	li 3,0
	ori 4,4,65535
	bl __static_initialization_and_destruction_0
	lwz 0,12(1)
	mtlr 0
	la 1,8(1)
	blr
.Lfe22:
	.size	 _GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader,.Lfe22-_GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader
.section	.dtors
	.long	 _GLOBAL_.D.RunConstructors__Q24EAGL13DynamicLoader
	.ident	"GCC: (GNU) 2.95.3 SN BUILD v1.76 for Nintendo Gamecube"

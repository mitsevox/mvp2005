/* The word in front of the list of start-up functions. SN's link script writes it and no file of the game's has it.
 * Our own script leaves the list to the files, so the word is a file here. */

.include "macros.inc"

.section .ctordtor, "wa"
.balign 4

.obj __CTOR_LIST__, global
	.4byte 0xFFFFFFFF
.endobj __CTOR_LIST__

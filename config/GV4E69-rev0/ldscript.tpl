/* Link script for SN's ngcld (GNU syntax). dtk copies it to build/GV4E69-rev0/ldscript.lcf.
   Each output section is pinned to its address in the original DOL. The small-data bases are the
   values the original entry code loads into r13 and r2 (0x80003108..0x80003114). */
ENTRY(__start)
SECTIONS
{
  _SDA_BASE_ = 0x806F69C0;
  _SDA2_BASE_ = 0x807069C0;
  /* Linker-defined addresses the SDK's OSInit reads (values from the original code's lis/addi). */
  _stack_addr = 0x80701020;
  _stack_end = 0x806F1020;
  __ArenaLo = 0x80701040;
  __ArenaHi = 0x81780000;
  .init     0x80003100 : { *(.init) }
  /* The mode code (the menu screens and the franchise code) stands after all other code, each of its two files
     on a 32-byte boundary. The game reads where the code of each ends (the overlays of assetmanager_all.cpp).
     The files are in src/ or, while the game links the original of one, in obj/. Their pooled functions and
     class tables (linkonce/) have the same file names and stay in their places. */
  .text     0x800034A0 : { *(EXCLUDE_FILE(*src/common/frontend/screens/screens_all.o *obj/common/frontend/screens/screens_all.o *src/common/tourneylogic/tourneylogic_all.o *obj/common/tourneylogic/tourneylogic_all.o) .text)
    . = ALIGN(32); *src/common/frontend/screens/screens_all.o(.text) *obj/common/frontend/screens/screens_all.o(.text)
    PROVIDE(lbl_8052A208 = .);
    . = ALIGN(32); *src/common/tourneylogic/tourneylogic_all.o(.text) *obj/common/tourneylogic/tourneylogic_all.o(.text)
    PROVIDE(lbl_805A2BB0 = .); . = ALIGN(32); }
  .ctordtor 0x805A2BC0 : { *(.ctordtor) }
  .rodata   0x805A2DA0 : { *(.rodata) }
  .data     0x8060F120 : { *(.data) }
  /* The start-up code clears the two sections of zeros between these names, which are SN's. */
  .bss      0x80686860 : { _f_bss = .; *(.bss) _e_bss = .; }
  .sdata    0x806EE9C0 : { *(.sdata) }
  .sbss     0x806EF380 : { _f_sbss = .; *(.sbss) _e_sbss = .; }
  .sdata2   0x806EFC40 : { *(.sdata2) }
}

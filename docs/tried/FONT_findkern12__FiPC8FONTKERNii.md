# FONT_findkern12 (0x803EB61C)

GV4E69-rev0, ProDG 3.9.3. The routine returns the first matching pair in the font-wide
kerning table.

- Array indexing and a local pointer to the indexed record both give 70.588234% in
  objdiff with the inherited `-O2`. The compiler advances the record pointer directly
  instead of forming a scaled index on every iteration.
- With `-O2 -fno-strength-reduce` the local-pointer form emits 17 instructions and the
  target's loop sequence, but the two indexed address instructions exchange their input
  registers. Fifteen of 17 instruction words agree after normalizing branch relocations.
  The library's existing profile remains in use.

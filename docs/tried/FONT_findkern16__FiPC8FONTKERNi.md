# FONT_findkern16 (0x803EB5E4)

GV4E69-rev0, ProDG 3.9.3. The routine scans the glyph's own kerning records for the
first record with the requested preceding code.

- Array indexing and a local pointer to the indexed record both give 64.64286% in
  objdiff with the inherited `-O2`. The compiler advances a pointer and an offset instead
  of scaling the loop index each pass. The local-pointer form is 40.0% against the target
  instructions in trial.py (16 instructions against 14).
- With `-O2 -fno-strength-reduce` the local-pointer form emits 14 instructions and the
  target's loop sequence, but the two indexed address instructions exchange their input
  registers. Twelve of 14 instruction words agree after normalizing branch relocations.
  The library's existing profile remains in use.

# EAGL::EAGLFont::drawarray (0x803E3280)

GV4E69-rev0, ProDG 3.9.3, `-O3 -G0`. Uses the recorded FONT, FONTCHAR and
FONTCHARBUF layouts and sends the four corners of each glyph directly to
GX.

- Reading the slots through `font->states` kept FONT as the base and gave
  97.43885% in objdiff.
- Keeping a pointer to the state array, which the target forms at
  0x803E32A8, gives 99.568344%. The byte-by-byte trial gives 93.5% because
  the compiler interchanges f4 and f5 for the X/Y scales and the
  right/bottom coordinates. The instruction count is 139 in both.
- Exchanging the order of the bottom and right declarations keeps the
  same 99.568344% score.
- Reading the X scale first, reading the scales inside the expressions, or
  computing UVs before the right and bottom edges gave 93.5% instruction
  similarity in scratch trials. Grouping the geometry by axis gave 48.7%
  or 50.2%, with 140 instructions. Expanding the initial position calculation
  into an assignment and an addition scored 78.4% to 84.2% and kept 139
  instructions. The original shared-state form remains in use.
- 2026-12-23: about 3,900 random combinations of the statement order, the
  scales in locals or read in place, the corners worked out per axis, a
  helper for a corner by value or by reference and the loop's form gave
  nothing above 93.5%. `for (; count > 0; ...)` gives 65.5%.

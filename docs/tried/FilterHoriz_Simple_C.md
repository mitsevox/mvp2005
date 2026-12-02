# FilterHoriz_Simple_C

Retail GV4E69-rev0, 0x80396E5C, using the pinned VP6 ProDG 3.9.3 `-O2` profile.

The retained eight-row loop using the common absolute-value declaration emitted 58 instructions against 60, with 54.24% normalized similarity and 84.63333% in objdiff. Widening the first pixel before computing the centered correction left the normalized score unchanged. The compiler's absolute-value intrinsic brought the normalized comparison to 64.41%, with the same two missing instructions. The common absolute-value form remains in the source. The absolute-value lowering and neighboring tap register allocation differ from retail.

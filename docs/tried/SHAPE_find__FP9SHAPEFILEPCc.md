# SHAPE_find directory lookup (GV4E69-rev0)

The directory walk uses the recovered file layout and tests the attached long name before the four-character name. Both return paths re-read the selected offset just as the target does.

- The typed array access and the recovered INLINESHAPE_pointer operation score 82.87805% in objdiff. The trial has 39 instructions versus 41, with 22.5% literal instruction similarity. GCC keeps an advancing entry pointer and addresses the short-name buffer from the stack directly. The target preserves the scaled index and the short-name buffer's address.
- The separate raw file entry is exact. The directory routine and candidate split remain `NonMatching`.

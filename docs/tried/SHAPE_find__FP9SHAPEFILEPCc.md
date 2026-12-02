# SHAPE_find directory lookup (GV4E69-rev0)

The directory walk uses the recovered file layout and tests the attached long name before the four-character name. Both return paths re-read the selected offset just as the target does.

- The typed array access and the recovered INLINESHAPE_pointer operation score 82.87805% in objdiff. The trial has 39 instructions versus 41, with 22.5% literal instruction similarity. GCC keeps an advancing entry pointer and addresses the short-name buffer from the stack directly. The target preserves the scaled index and the short-name buffer's address.
- The separate raw file entry is exact. The directory routine and candidate split remain `NonMatching`.
- Keeping a pointer to the local short-name buffer raised the scratch comparison to 24.7% instruction similarity with 40 instructions. The compiler still advances the directory entry pointer, while the retail loop retains the scaled index. Using `SHAPE_name`'s returned pointer shortened the body to 38 instructions and scored 22.8%.

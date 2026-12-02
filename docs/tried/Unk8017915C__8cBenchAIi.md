# cBenchAI player setup flag (0x8017915C)

The source validates the side and returns its team's +0x90 field. Objdiff gives 83.82%, with
the original 68-byte extent. The normalized instruction comparison gives 76.5%. ProDG computes
the first team's field address and uses `lwzx` for the stride. Retail first combines the scaled
index with `this` and then loads at the full field displacement. The typed array access remains
in the NonMatching unit.

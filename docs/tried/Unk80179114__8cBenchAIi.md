# cBenchAI scene request handler (0x80179114)

The source validates the side and sets its team's +0x8C field to 1. Objdiff gives 81.39%, with
the original 72-byte extent. The normalized instruction comparison gives 72.2%. ProDG computes
the first team's field address and uses `stwx` for the stride. Retail first combines the scaled
index with `this` and then stores at the full field displacement. The typed array access remains
in the NonMatching unit.

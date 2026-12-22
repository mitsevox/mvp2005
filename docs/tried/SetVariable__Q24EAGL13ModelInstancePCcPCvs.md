# EAGL::ModelInstance::SetVariable (0x803D7A1C)

GV4E69-rev0, ProDG 3.9.3, `-O3 -G0`, 2026-12-22. **Best plausible form 89.23% (objdiff), committed as
a partial body.** 50 instructions against 56.

The target turns each of the three `strcmp` results into a 0 or 1 word (`subfic`, `adde`) and then
compares that word with 1. Ours tests the `strcmp` result itself, so each of the three tests is two
instructions short. Everything else is the same.

**Tried (`tools/match/trial.py`), none keeps the word:**

- a helper returning the comparison, as `bool`, `int`, `unsigned char` and `short`, with and without
  `== true` or `== 1` at the call;
- the helper with a ternary, with an `if`/`else` and with a result variable;
- the comparison written in the function, stored in one variable shared by the three tests, and in
  a variable for each test;
- the helper taking its names by reference, and a second helper around the first.

GCC 2.95 folds the word away in all of them. A form that keeps it would have to hide from the
compiler that the word is only 0 or 1.

# ChooseAdjustedSwing

| Form | GV4E69-rev0 result |
| --- | --- |
| Mode decision first, two conditional-choice expressions and a common final store | 89.89916% objdiff, 117 instructions versus 119. |
| Reverse the two ordered tests with negated predicates and explicit assignments | 86.4% instruction likeness, 117 instructions. |
| Put the non-mode-2 path first | 83.8% instruction likeness, 115 instructions. |
| Name the unit draw limit for all three inline calls | 77.0% instruction likeness, 120 instructions. |
| Named limit together with the negated predicates | 77.8% instruction likeness, 120 instructions. |
| Early store and return for mode 2 | 85.6% instruction likeness, 117 instructions. |

The compiler merges the mode-2 return choice with the first successful draw and
allocates different fallthrough defaults for the alternate branches. Retain the
ordered and unordered decisions and the three retail Random line numbers.

Exact (100% objdiff) with an early return for mode 2, a store to mSwing.mUnk10 in each arm and the draws through `cTPScene::RandomFloat`.

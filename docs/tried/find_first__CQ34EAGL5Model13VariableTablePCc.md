# Model::VariableTable::find_first

Target GV4E69-rev0, 0x803D775C..0x803D77EC, 36 instructions. The code walks sixteen-byte records and compares each name with the supplied prefix. It returns the first match or the end of the table. The target stores each fresh end position at stack +0x8, right after the loop test at 0x803D77C4 has read it, and nothing reads it back.

The current source is a guarded do loop with 36 instructions, 92.611115% in pinned objdiff. The frame size, the stored end position and the branch layout differ. The unit links the original code.

## What matches, and why it is not in the source

With a copy constructor on `VariableTable::iterator`, all 36 instructions match:

```cpp
const Variable* variable = mVariables;
if (variable == end().mVariable)
    return iterator(variable);
while (strncmp(prefix, variable->mName, strlen(prefix)) != 0) {
    ++variable;
    if (variable == end().mVariable)
        break;
}
return iterator(variable);
```

The same copy constructor breaks `find_end`, which is exact without it: 42 instructions against 39 (66.7%). Starting `find_end` from `mVariables + mCount` instead of `end()` gives 39 instructions with one pair of operands swapped at 0x803D73A0 (97.4%). Computing the address in integers makes both exact, but no programmer would write that. One class has to serve both functions, so `find_first` stays inexact.

## Tried at `-O3 -G0` (`tools/match/trial.py` ratio, no copy constructor unless noted)

| Form | Instructions | Alike |
| --- | ---: | ---: |
| Iterators in a `for` or `while`, compared by reference or value | 40 to 42 | 30.8% to 42.1% |
| Iterators in a guarded `do` loop | 44 | 70.0% |
| The matching form above without the copy constructor | 35 | 81.7% |
| The end position in a variable refreshed at each step | 35 | 81.7% |
| Iterator with `operator=` and a conversion to a pointer, `while` and `do` | 37 and 36 | 60.3% and 77.8% |
| Copy constructor, `while (variable != end().mVariable)` with an early return | 37 | 84.9% |
| Copy constructor, guarded `do` loop | 42 | 92.3% |

A lead: the original places `find_end` before the unit's static initializer. GCC 2.95 does that with functions it judged too large to inline, at `-O3`. Ours comes after it, so EA's `find_end` had more code before optimization than ours, probably more iterator operations. No form with more of them has matched.

# gaussian

Retail GV4E69-rev0, 0x80396328. Trials used the configured VP6 ProDG 3.9.3 `-O2` profile and normalized instruction comparison against the split retail symbol.

| Source form | Trial result |
| --- | --- |
| Direct density expression using the previous math header | 46.15%, 37 instructions against 28. The undeclared exp yields an integer result and an unwanted integer-to-double conversion. |
| Direct expression with declared double exp and sqrt | 71.43%, 28 against 28. Eight differences are the frame size or save and restore offsets. |
| Compute exponential weight and normalization in separate double locals | 71.43%, 28 against 28. The same frame-size difference remains. |

The submitted source uses the double literals read at 0x80607418 and 0x80607420. The compiler reserves 0x18 bytes of stack against the retail 0x28. The earlier profile measurement in `docs/compiler.md` records an exact scratch form. Its stack-frame formation remains unresolved in the checked-in source. The final objdiff report scores the function at 99.71429%.

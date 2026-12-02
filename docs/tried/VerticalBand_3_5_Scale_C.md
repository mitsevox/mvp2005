# VerticalBand_3_5_Scale_C

Retail GV4E69-rev0, 0x803A0408. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and compared normalized instructions against the retail object.

| Source form | Trial result |
| --- | --- |
| Precompute the row offsets before the column loop | 30/45 normalized instructions. Register allocation differs and the offsets are computed before the width test. |
| Address each sample using its row number times the pitch | 43/45 normalized instructions. The final tap is loaded into r0 and multiplied in place, whereas retail loads r9 and multiplies into r0. |
| Read row 1 before row 0 in the indexed form | 43/45. The compiler retains the same final-tap register. |

The indexed form uses the same row expressions as the other vertical scalers. Objdiff scores the function at 99.77778%.

# VerticalBand_4_5_Scale_C

Retail GV4E69-rev0, 0x803A01D4. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and compared normalized instructions against the retail object.

| Source form | Trial result |
| --- | --- |
| Precompute the row offsets before the column loop | 28/45 normalized instructions. Register allocation differs and the offsets are computed before the width test. |
| Address each sample using its row number times the pitch | 42/45 normalized instructions. The first two samples and their weighted products use a different schedule and registers. |
| Read row 1 before row 0 in the indexed form | 42/45. The compiler retains the same first-sample schedule. |

The indexed form uses the same row expressions as the other vertical scalers. Objdiff scores the function at 90.4%.

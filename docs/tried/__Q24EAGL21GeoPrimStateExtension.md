# GeoPrimStateExtension constructor (GV4E69-rev0)

The constructor at `0x803DBE8C` writes defaults to eleven of the fifteen words of
`GeoPrimStateExtension::State`. The four custom GX blending fields at `+0x18..+0x24` receive
their values only when the caller selects a custom blend mode.

The source writes the verified defaults. ProDG 3.9.3 at the configured EAGL profile `-O3 -G0`
schedules the stores to `mAlphaTestEnable` and `mCullDirection` before `mAlphaUpdate`. The
target schedules both at the end. Objdiff reports **99.10526%**. The original unit remains
`NonMatching`.

| Layout of source assignments | Instructions alike in `tools/match/trial.py` |
| --- | ---: |
| In target store order | 89.5% |
| In field layout order | 84.2% |
| Alpha test settings together, then other controls and alpha writes | 89.5% |
| Alpha update and alpha enable together | 89.5% |
| Draw settings, depth and culling, then alpha write and test flags | 78.9% |
| Draw settings, depth and culling, then alpha test and write flags | 89.5% |
| Same as above, with cull direction before cull enable | 84.2% |
| Draw settings in field layout order, then GX flags | 78.9% |

2026-12-22: the order of the source assignments can give the target's stores exactly, for example by
offset 8, 20, 0, 52, 12, 16, 48, 40, 56, 44, 4. The four constants are then loaded in another order
(144, 16, 4, 3 against the target's 144, 3, 16, 4), and no order tried gives both.

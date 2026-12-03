# `Reset__15cFielderAIUnkC4P6cScene`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielder profile.

| Source form | Objdiff |
| --- | ---: |
| Independent assignments, clearing the trailing four floats in layout order. | 84.92857% |
| Chained zero assignment for the trailing four floats. | 84.92857% |

Both forms clear the same fields with the same values. The compiler puts
the stores to +0x4 and +0x14 earlier than retail. The independent
assignments follow the record layout and are retained.

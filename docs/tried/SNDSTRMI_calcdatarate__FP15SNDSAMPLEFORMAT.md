# SNDSTRMI_calcdatarate

GV4E69-rev0, `sst.c`, entry `0x803A9BEC`. The linked build uses the original object.

- A `switch` on the representation scored 25.23% in objdiff. The compiler orders the cases differently and introduces a table.
- The representation checks written as an ordered `if`/`else if` chain score 84.17% in objdiff. The last two format checks still share the equivalent branch in a different order, and the rate and format registers differ at entry.

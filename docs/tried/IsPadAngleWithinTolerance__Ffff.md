# Controller angle tolerance

GV4E69-rev0, 0x802D7FAC. The helper wraps the difference between two directions to the nearest equivalent angle, then tests its magnitude against the caller's float tolerance.

The retained form uses the shared angle wrapper and gives the original 40-instruction extent. The compiler reserves a 40-byte frame where retail reserves 48 bytes, changing the offsets of the spilled floats. Objdiff scores **99.625%**.

| Form | Pinned instruction trial | Difference |
| --- | ---: | --- |
| Named wrapped difference | 62.50% | Same instruction count with a smaller frame |
| Compare the inline wrapped difference | 64.10% | Drops two float moves |
| Name the magnitude instead | 62.50% | Same smaller frame |
| Name the tolerance separately | 70.73% | Adds two float moves |
| Reverse the comparison operands | 57.50% | Changes the comparison sequence |

The original body remains linked.

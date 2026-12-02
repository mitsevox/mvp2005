# TARExtension::SetClut (GV4E69-rev0)

At `0x803DDAC0`, the target checks the texture is indexed, selects the palette format and initializes the GX palette from the shape's inline or referenced data.

| Source form under the existing `-O2 -G0` | Objdiff |
| --- | ---: |
| Early invalid return, default and 32-bit clut use one switch label | 81.051285% |
| Positive guard with format dispatch and a separate entry count | 96.84615% |

The second form matches the null checks, entry-count load, referenced-data lookup and GX arguments. ProDG pivots the switch comparison at 50, while the target pivots at 49. The target explicitly compares the 32-bit clut format and sends its first halfword plane through the same IA8 format as the fallback.

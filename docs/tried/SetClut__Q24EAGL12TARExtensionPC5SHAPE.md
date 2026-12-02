# TARExtension::SetClut (GV4E69-rev0)

At `0x803DDAC0`, the target checks the texture is indexed, selects the palette format and initializes the GX palette from the shape's inline or referenced data.

| Source form under the existing `-O2 -G0` | Objdiff |
| --- | ---: |
| Early invalid return, default and 32-bit clut use one switch label | 81.051285% |
| Positive guard with format dispatch and a separate entry count | 96.84615% |
| Positive guard with explicit IA8, RGB565, RGB5A3 and 32-bit clut cases | 100%, 39 instructions |

The three-format switch pivots at 50. Listing the supported IA8 format (`GSH_CLUT_AL_88`) alongside the other formats shifts the pivot to the target's 49 while keeping the default IA8 fallback. The 32-bit clut still sends its first halfword plane as IA8.

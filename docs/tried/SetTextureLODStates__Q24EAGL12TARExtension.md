# TARExtension::SetTextureLODStates (GV4E69-rev0)

At `0x803DD2A0`, the target selects mip, filter and bias overrides and programs GX's texture sampler. TAR keeps the existing `-O2 -G0` profile.

| Source form | Objdiff |
| --- | ---: |
| Integer mip mode, implicit default anisotropy and static Device context getter | 96.57241% |
| Typed mip mode and explicit default anisotropy mode, with the static Device context getter | 98.06896% |
| Compare the incoming override before selecting the mip mode, with the receiver passed to the context getter | 99.206894% in the target report |

The final body omits the target's separate copy of the mip override into a second register. The remaining control flow and GX calls follow the target layout. The retail caller sequence supplies the current Device as receiver to its render-context getter.

# Texture BeginFrame (GV4E69-rev0)

At `0x803E032C`, the texture context reads the current screen and texture dimensions, selects the texture target, invalidates the GX caches, and applies its draw state and pixel format. The unit builds at the EAGL `-O2 -G0` profile.

| Source form | Objdiff |
| --- | ---: |
| Current-device lookup written as the receiver of the static context getter | 97.22667% |
| Explicit device local and culling before depth writes | 98.58667% |

The latter retains the retail device lookup and draw-state ordering. The target computes the private subobject address in `r31` from `r30`. The compiled source folds the member offset into the load. A shared dimension helper was emitted out of line and scored approximately 90.8%. The unit remains `NonMatching`.

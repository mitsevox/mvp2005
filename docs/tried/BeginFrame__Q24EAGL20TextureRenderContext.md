# Texture BeginFrame (GV4E69-rev0)

At `0x803E032C`, the texture context reads the current screen and texture dimensions, selects the texture target, invalidates the GX caches, and applies its draw state and pixel format. The unit builds at the EAGL `-O2 -G0` profile.

| Source form | Objdiff |
| --- | ---: |
| Current-device lookup written as the receiver of the static context getter | 97.22667% |
| Explicit device local and culling before depth writes | 98.58667% |

The explicit device local retained the retail device lookup and draw-state ordering. Referencing the private state specifically for the size query keeps the target's separate subobject address in `r31` and makes the body exact. A shared dimension helper was emitted out of line and scored approximately 90.8%. The unit remains `NonMatching`.

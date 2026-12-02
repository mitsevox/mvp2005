# DrawMotionBlurPoly (GV4E69-rev0)

At `0x803D83BC`, the screen draws the previous frame as a textured quad. The source uses the retail alpha scale of `224.0f`, the orthographic far plane of `-1.0f`, and SDK vertex writes.

| Source form | Measured comparison |
| --- | ---: |
| Late matrix declaration, direct GX quad vertices and an early return for zero alpha | 97.88820% objdiff, 84.47% trial |
| Move the projection matrix before the texture or alpha setup | 83.23% trial |
| Draw inside an alpha conditional, use `Colour`, or apply the RGB bits after initializing the local | 84.47% trial at best |

The body has the retail instruction count. The current mismatch is the assignment of the receiver, colour, projection and reusable zero address to saved registers, plus the schedule of the OR that builds the packed colour. The unit remains `NonMatching`.

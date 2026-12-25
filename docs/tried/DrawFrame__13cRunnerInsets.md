# cRunnerInsets::DrawFrame (0x802FDEC4)

GV4E69-rev0, `src/common/interface/runnerinsets.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.
The figures say how much of the instructions is like the target, with ours of the target's.

- Draws the picture of the background. As committed 89.8%, 74 of 73 instructions. The target clears r9
  once, for the two zeros on the stack and for the argument in r9. Ours clears r0 for the first two
  and r9 on its own. `DrawDiamond` differs in the same way.
- Tried without a change: the half of the size in a local, the address of the picture's part as
  `gInsetPictureAreas + n`, and an int for the layer of `DrawStamp`.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `corner` worked out in the call | 53.1%, 74 instructions. |
| The packed color in a local | 74.0%, 73 instructions. |
| The packed color in a local before `corner` | 53.7%, 76 instructions. |
| Without the local `render` | 76.7%, 73 instructions. |
| A local for the angle | 28.2%, 76 instructions. |
| A copy of the size | 37.1%, 78 instructions. |
| `DrawStamp` with references for the two pairs | 62.3%, 65 instructions. The functions beside it that call it and are exact get worse too. |

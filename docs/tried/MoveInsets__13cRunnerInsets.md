# cRunnerInsets::MoveInsets (0x802FD6CC)

GV4E69-rev0, `src/common/interface/runnerinsets.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.
The figures say how much of the instructions is like the target, with ours of the target's.

- Puts the runners in the small pictures and slides a picture to the next place. As committed 96.6%,
  238 of 238 instructions.
- In the second loop our compiler works out the addresses of `mViews` and `mShown` before the test of
  `show`. The target works out `mViews` in each arm. After that two pairs of instructions change
  places.
- Tried without a change: `show` as a bool, or set by `== 0`; `mViews[i]` through an inline function
  in either arm or in both.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `mShown[i]` passed without the local `runner` | 96.2%, 238 instructions. The same with `continue`, with `show` stored in `mVisible`, and with a local for the camera. |
| The arms the other way round, or as a switch | 95.8%, 238 instructions. |
| `mViews[i]` in a local before the test | 85.0%, 235 instructions. |
| `*(mViews + i)` | 78.2%, 238 instructions. |
| `show` set in both arms of the first if | 59.7%, 241 instructions. |
| An `i` for each loop | 87.4%, 238 instructions. |
| `duration` as a number | 82.5%, 235 instructions. The target loads the 0.35 at the top. |
| `duration` not const | 82.3%, 243 instructions. |
| `duration` in the first loop, or where it is used | 84.5%, 238 instructions, and 86.0%, 239 instructions. |
| `left` declared before `right` | 91.2%, 238 instructions. |
| `part` in one step | 92.0%, 236 instructions. |

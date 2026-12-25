# cPitchMeter::DrawStrikeZone (0x802F6294)

GV4E69-rev0, `src/common/interface/pitchmeter.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.
The figures say how much of the instructions is like the target, with ours of the target's.

- Draws the corners of the strike zone, the umpire's own zone for the debug menu, and the batter's
  nine cells. As committed 99.5%, 1,764 of 1,764 instructions.
- In the loop over the cells our compiler keeps the address of `color` in r24 from before the call of
  `GetCell` on. The target works the address out again after the call.
- Tried without a change: `GetCell` with a reference for the color, a reference to `color` after the
  call that the rest of the loop uses, the same reference inside the if, and the three locals of the
  loop in another order.

| C++ form | GV4E69-rev0 |
| --- | --- |
| A pointer to `color`, passed to `GetCell` and used after it | 99.2%, 1,764 instructions. |
| `color` copied from another local that `GetCell` fills | 99.2%, 1,764 instructions. |
| The alpha read into a local | 99.0%, 1,766 instructions. |
| The alpha set to 0 in an else | 98.5%, 1,772 instructions. |
| Without `nearer`, or with 0.0f in its place in the sum | 57.8%, 1,763 instructions. The target keeps a 0.0 on the stack. |
| `nearer` not const | 96.9%, 1,766 instructions. |
| The two limits of the alpha with MIN | 98.2%, 1,762 instructions. |
| `full` copied from `alpha` | 98.3%, 1,760 instructions. |

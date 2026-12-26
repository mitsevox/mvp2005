# cFEEventHandlerDistance::UpdateScore (0x800AF688)

GV4E69-rev0, `src/common/frontend/ingame/feeventhandlerhrd.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Counts the distance on the screen up to the real one. 81.5% in trial.py, 124 instructions
  against 124. 22 of them differ, most of them in the registers.
- The clearing of the first animation (0x800AF6E8): the original stores the word it read from the
  second animation, which is known to be 0 there. Ours stores the 0 that `findBall` starts with.
  Storing `counting` itself changes nothing.
- The step of three feet (0x800AF754 to 0x800AF7B8): the original keeps the distance in r0 and
  copies the sum to r11, one register for the result of both arms and of the two limits. Ours
  copies in another order.
- By script, random changes of the statements, locals and types at once for some minutes: none better.
- Tried, about 90 ways: `MIN` and `MAX` as macros, as templates and as inline functions, each with
  the comparison both ways round and with one or two returns; `CLAMP` and `Clamp`; the result in
  one variable for both arms or in one each; the limits written out; the members through accessors
  or read into locals first; `findBall` as `bool`, `int`, `char` and `unsigned char`. The best of
  them had 20 differing instructions.

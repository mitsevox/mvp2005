# PlacePitcher (0x800F26FC)

GV4E69-rev0, `src/common/frontend/screens/fescenariooptions.cpp`. ProDG 3.9.3, `-Os -G0
-ffloat-store -ffast-math`.

- 99.9% in objdiff, 95 instructions against 95.
- The one difference is the first test of `isPitching`: the original compares it with 1 both times,
  ours with 0 the first time.
- With `== 1` in both places the compiler makes the comparison once and keeps the answer (94
  instructions). The original must have two forms that GCC 2.95 takes for different ones until late.
- Tried without a change: the second test as the plain one and the first with `== 1`; a bool, an
  unsigned char or an enum for the flag; `!= 0`, `> 0`, `& 1` and `^ 1`; a switch for either test
  (94, as with `== 1` twice).
- Further off in trial.py, where the committed form has 97.9%: `CountBaseRunners` of the game for the
  loop (88.4%), the other side in the call instead of a local (81.5%), the outs by an inline function
  (89.2% with a bool, 74.7% with an int), the two flags kept apart (74.0%).

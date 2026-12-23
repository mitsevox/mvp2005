# CanBeOnBase (0x800F1DF4)

GV4E69-rev0, `src/common/frontend/screens/fescenariooptions.cpp`. ProDG 3.9.3, `-Os -G0
-ffloat-store -ffast-math`.

- 90.9% in objdiff, 155 instructions against 157.
- The same copy as in ShowMatchup (0x80118F8C): four words are filled at +0x28 of the stack, copied to
  +0x18 and then to +0x8, and the original reads the first set back from memory. Ours keeps some of
  them in registers. The registers after it differ for that reason.
- Three locals, each assigned from the one before, are closer (82.1% in trial.py, where the committed
  form has 47.4%). Nobody would write that, so it is left out.
- Reading the outs each time gives 157 instructions and 66.9%, but the original loads them once,
  beside the inning. The count is right by accident.
- Tried without a change: an early return for a place without a player.
- Further off in trial.py: the runs (36.7%) or the inning (46.0%) read each time, the place in the
  order as an int (46.8%). The bases as an initialiser: 51.3%, but only 147 instructions, for one of
  the copies is gone.

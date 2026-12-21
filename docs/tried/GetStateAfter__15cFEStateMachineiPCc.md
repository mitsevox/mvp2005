# cFEStateMachine::GetStateAfter (0x800AA1A8)

GV4E69-rev0, `src/common/frontend/festatemachine.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Finds the state's record, then its first transition's target or the one the named control leads
  to. 93.2% in objdiff, 59 instructions against 60.
- The difference is in the second case: the original puts the addresses of both locals, the
  control's name and the exit, in saved registers before it calls the name's constructor. Ours
  computes the exit's address where the call needs it.
- Tried without a change there: the exit set by its constructor, by assignment and as a plain int;
  a separate variable for the next state; an inline function around the last step; the name built
  from the text by the second constructor (another call); a null check on the control inside.

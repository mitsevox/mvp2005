# cFEGridGroup::cFEGridGroup (0x800C9084)

GV4E69-rev0, `src/common/frontend/fegridgroup.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- The table's constructor stores its arguments. Exact since 2026-12-27 through one labelled fake
  match: a test that is never true, `if (rowCount + 1 == rowCount)`, in front of the store of the type.
  The test leaves no code, but a new block of instructions begins behind it, so the type is stored
  after all members of the list. EA's own form is still open.
- Without the test: 95.2% in objdiff, 94.4% in trial.py, 90 instructions against 90; 16 words differ,
  all in the last block after the four repeat timers.
- The difference is order alone: the original loads the type (`li 8`) and stores it after the store
  of `mScreen`, as if a new block began there. Ours mixes the two with the stores before them, unless something ends the block.
- Tried, still 16 words: `mMeterWidth` and `mScreen` in the member list or in the body, in every
  order; each of the other members, alone or in groups, moved from the list to the body (over 30
  ways); an inline setter for the type.
- By script, random changes, several at once, for some minutes: none better than those below.
- `mType`, `mScreen` and `mMeterWidth` set in the body in that order: 96.7% in trial.py, the best
  plausible form. The type then comes before the two others, not behind them. Set through
  inline functions, by value or by const reference, they give the same code.
- Setting `mType` and then `mScreen` in the body leaves 6 words. An empty loop before the type
  leaves 2.
- A test that the compiler sees through earlier, such as `if (0)` or one of a constant, begins no new
  block: still 16 words.

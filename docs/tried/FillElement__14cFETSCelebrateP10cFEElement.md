# cFETSCelebrate::FillElement (0x80138128)

GV4E69-rev0, `src/common/frontend/screens/fetscelebrate.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Exact since 2026-12-27 through one labelled fake match: in the last arm the first child is filled
  in front of the loop over the others, with a second call. The compiler joins the two calls again
  after the registers are given out, so the code is that of one loop. EA's own form is still open.
- The best plausible form has one plain loop over the children: 99.8% in objdiff, 95.6% in trial.py,
  228 instructions against 228. The one difference is in the registers: the original keeps the screen in r27 and the high half of
  the address of `sHomeTeamName` in r26, ours the other way round. The name is read twice there,
  because EA compares with "NGAWAY" over the length of "NGHOME".
- The compiler gives r27 to the one with the higher weight: uses times their logarithm, over the
  length of its life. The address has 3 uses over 24 instructions, the screen 7 over 130. One more use
  of the screen that is gone later, or five more instructions between the two readings of the name,
  turns it round. The second call is such a use.
- Tried without a change in about 200 forms: the texts compared by an inline function (75.9%), the
  name in a local (89.2%), getters for the name and the two teams, a loop for each kind of group, a
  switch for the kind.
- With `sAwayTeamName` over its own length the function has both names' registers in another way
  (97.8%, 228), but the original does read the length of `sHomeTeamName`.
- The group is reached with a cast. Through `AsGroup()`: 92.6% (230 instructions) in
  `tools/match/trial.py`, where the plain loop has 95.6%.

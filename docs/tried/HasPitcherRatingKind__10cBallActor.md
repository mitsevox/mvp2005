# cBallActor::HasPitcherRatingKind (GV4E69-rev0)

The checks compare rating 0 of scene player 0 with the four codes observed
at 0x801888E4–0x80188900. Their original meanings are unresolved.

- Existing `cTPScene::GetPlayer` and `cPlayerRatings::Get` followed by the
  four equality tests compile to 23 instructions against 24, 72.3% alike in
  `trial.py` and 73.542% in objdiff.

The current `GetPlayer` definition inlines the scene access, while retail
calls it out of line at 0x801888D4. The branch result also uses a temporary
register. The function retains the canonical scene accessor.

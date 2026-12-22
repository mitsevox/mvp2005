# cPlayer::GetHipsAtTime (0x80244CB8)

**83.8% (trial comparison; report 47.16%), 2026-12-22, player lane.** Same 37 instructions in another
order: the target loads all three words of `gNoCoords` and the hips' node number before it stores
any of them, ours stores the first word earlier. No form tried moved that store.

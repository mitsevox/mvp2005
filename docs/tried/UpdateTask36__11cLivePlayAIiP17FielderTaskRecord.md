# cLivePlayAI::UpdateTask36 (0x8021E258, GV4E69-rev0)

The source gives 93 of the target's 94 instructions. In the last branch the target loads the player the ball is thrown
to and compares the ball's holder with 0 again before it tests that player (`cmpwi r9, 0; lwz r0, 0x374(r30); bne`). The
source reuses the comparison made at the top of the function. Scores are from `tools/match/trial.py` with each form on
2026-12-22.

| Form | Score |
| --- | --- |
| Two tests of the ball, then the holder against the fielder (in the source) | 85.6% |
| The holder in a local | 85.6% |
| The last branch's two tests in the other order, or `!ball->mAttachedPlayer` | 85.6% |
| One condition around the whole body, or nested ifs | 85.6% |
| The ball from `GetBall()` | 85.6% |
| The receiver read into a local before the test | 85.6% |
| The fielder on the left of the comparison with the holder | 84.5% |
| The last test through an inline that returns a bool | 81.0% to 83.8% |
| The receiver in a local that is 0 while somebody has the ball | 95.7%, 94 instructions; not used: nothing else shows that local |

# cOverlayManagerGame's constructor (0x800AC128)

GV4E69-rev0, `src/common/frontend/ingame/overlaymanagergame.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Makes the handler of a game. 86.8% in trial.py, 53 instructions against 53. The only difference
  is that the count and `i` have each other's register, r28 and r27, in 7 instructions.
- The constructor of the batting minigame's manager (0x800AECE8) is written the same way and is
  exact.
- Tried without a change: the handler in a variable of its own class; the answer of `GetInterface`
  in a local; the two calls in one expression; the loop as a `while`; `i` declared before the loop;
  `i++`; a local copy of the count. The loop over `mSceneCount` and the scene in a local give 54
  instructions.

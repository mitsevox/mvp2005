# cOverlayManagerGame::ShowOverlay (0x800AC3CC)

GV4E69-rev0, `src/common/frontend/ingame/overlaymanagergame.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Goes to the screen of an overlay. 93.8% in trial.py, 195 instructions against 195. 14 differ.
- The address of the event is set up two instructions later in the original (0x800AC494).
- The place of the text in the table, the name and the address of the front end's manager are in
  r28, r29 and r30. Ours has them in r30, r28 and r29.
- Tried: the event raised through an inline function with six different parameter lists; the name
  made from the text at once; the text in a local; `strlen` compared with 0; the event made from
  `mOverlay`; the scene in a local. None comes closer. With `mOverlay` stored after the table, 40
  instructions differ.

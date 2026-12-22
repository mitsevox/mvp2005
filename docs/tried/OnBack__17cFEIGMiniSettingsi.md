# cFEIGMiniSettings::OnBack (0x80114D14)

GV4E69-rev0, `src/common/frontend/screens/feigminisettings.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- 97.8% in objdiff, 90 instructions against 90.
- The one difference is an order: the original puts the popup in r3 for `Set` two instructions later
  than ours.
- Tried without a change: the width, the text or the callback in a local, the popup declared before
  it is found, the manager in a local, the callback with its class and `&`, `PAD_OWNER` as a number,
  a return at the end of the first branch, the popup copied to a second local.
- Further off: the two branches the other way round (51.1% in a word by word comparison, where the
  committed form has 98.8%).

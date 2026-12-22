# cFEText::cFEText (0x800D388C)

GV4E69-rev0, `src/common/frontend/fetext.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- The constructor stores its arguments and makes the text. 96.3% in objdiff, 107 instructions against
  107; 2 words differ.
- The difference is the order of two instructions that do not depend on each other: the store of
  `mAlignment` and the insert of the `mUpperCase` bit into the word at +0x68.
- Tried without a better result: the alignment, the four bits of +0x68 and the word at +0x6C in 22
  orders, each with the first 0 to 6 of them in the member list and the rest in the body; the bits
  of +0x70 and the four words after them at other places among those, in some 170 orders; the two
  offsets in the body. The best of them keep the 2 words; clearing the fourth bit after the
  capitals, as the original's code does, leaves 6 or more.

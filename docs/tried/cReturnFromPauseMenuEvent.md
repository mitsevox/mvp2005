# cReturnFromPauseMenuEvent on the stack above offset 8

GV4E69-rev0, `src/common/frontend/screens/`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

Six functions make this event and raise it on the scene's node. Where the event lies at +0x8 of the
stack they match; where the name of a screen lies there first and the event at +0x18, they do not:

| Function | Address | objdiff |
| --- | --- | --- |
| `cFEControllerMenu::GoToStart` | 0x800EEDB0 | 95.9% |
| `cFEIngameCtrlrMenu::OnNavBar` | 0x800EF5B0 | 96.6% |
| `cFEIngameCtrlrMenu::GoToMenu` | 0x800F0678 | 99.7% |
| `cFEIGMiniOptions::OnNavBar` | 0x800F5B1C | 98.8% |
| `cFEIngameTuningSel::OnButton4` | 0x800F5F48 | 96.3% |
| `cFEPauseMenu::OnNavBar` | 0x80105F1C | 95.2% |

- The original computes the event's address where it passes it (`addi r5,r1,0x18`). Ours keeps it
  in a saved register from before the constructor on, one instruction more, and the saved registers
  after it move by one.
- The same is still to come in 0x801065AC, 0x8010FC20, 0x8011489C, 0x80114AB8 and 0x80117BBC.
- Tried in GoToStart, where the committed form has 50 instructions for 49: the scene in a local, the
  event in a block of its own, the event made by an assignment and through a reference to a
  temporary (no change); the code as a constant or in a local (further off); the name in a block of
  its own, and the event declared before the name (further off, the stack is laid out differently);
  the event made with new (49 instructions, but no stack object).

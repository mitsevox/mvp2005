# cReturnFromPauseMenuEvent on the stack above offset 8

GV4E69-rev0, `src/common/frontend/screens/`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

Eleven functions so far make this event and raise it on the scene's node. Where the event lies at
+0x8 of the stack they match; where the name of a screen lies there first and the event at +0x18,
they do not:

| Function | Address | objdiff |
| --- | --- | --- |
| `cFEControllerMenu::GoToStart` | 0x800EEDB0 | 95.9% |
| `cFEIngameCtrlrMenu::OnNavBar` | 0x800EF5B0 | 96.6% |
| `cFEIngameCtrlrMenu::GoToMenu` | 0x800F0678 | 99.7% |
| `cFEIGMiniOptions::OnNavBar` | 0x800F5B1C | 98.8% |
| `cFEIngameTuningSel::OnButton4` | 0x800F5F48 | 96.3% |
| `cFEPauseMenu::OnNavBar` | 0x80105F1C | 95.2% |
| `cFEIngameTuning::OnButton4` | 0x801065AC | 96.4% |
| `cFEIngameSettings::OnButton4` | 0x8010FC20 | 98.8% |
| `cFEIngameSettings::StoreAndResume` | 0x8011489C | 92.0% |
| `cFEIGMiniSettings::OnButton4` | 0x80114AB8 | 98.9% |
| `cFEIGMiniSettings::StoreAndResume` | 0x80117BBC | 92.0% |

- The original computes the event's address where it passes it (`addi r5,r1,0x18`). Ours keeps it
  in a saved register from before the constructor on, one instruction more, and the saved registers
  after it move by one.
- Tried in GoToStart, where the committed form has 50 instructions for 49: the scene in a local, the
  event in a block of its own, the event made by an assignment and through a reference to a
  temporary (no change); the code as a constant or in a local (further off); the name in a block of
  its own, and the event declared before the name (further off, the stack is laid out differently);
  the event made with new (49 instructions, but no stack object).
- Tried in StoreAndResume of cFEIGMiniSettings, where the committed form has 53 instructions for
  52: the raise in an inline function that takes the event by pointer or by reference, the code in
  a local, the event through a const reference to a temporary, `GetCode()` for the code (no
  change); the event as a local of an inline function (55).
- What the original must have: something that ends a loop between the constructor and the raise. An
  empty `do {} while (0)` there gives all 52 instructions of StoreAndResume, because GCC 2.95 does
  not carry an address across the end of a loop. That is what a debug macro leaves when it is
  compiled to nothing. Nothing in the binary shows such a macro, so the code does not have it.
- The same empty loop in the constructor of the event, so in every function that makes one: eight
  of the nine written by then match (`cFEIngameCtrlrMenu::OnNavBar` 98.6%), but
  `cFEIngameBoxScore::OnButton4` and `cFEIGRosterPOpt::Pick`, which match without it, no longer do
  (91.7% and 95.7%). Those two raise the event without a screen name before it. In the constructor
  of `cGameEvent` it breaks more than fifty functions. So whatever it is stands in the code of
  these functions, not in the event.

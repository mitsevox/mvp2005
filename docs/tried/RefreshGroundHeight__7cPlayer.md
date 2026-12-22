# cPlayer::RefreshGroundHeight (0x8023E448)

**Report 95.57%, 2026-12-22, player lane.** The differences start at the copy of `position` that is
passed to `fn_801850B4` (`spot`). The target loads the copy's y and z back before it reads the
stadium's arguments and keeps both in scratch registers. Ours loads them after `mScene`, runs out of
scratch registers and saves r30 as well as r31. The code before the copy is the same.

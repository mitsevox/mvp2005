// playerslots.h: which field slot a runner has for a base. The file name is ours; the code is in
// player.cpp.
#ifndef PLAYERSLOTS_H
#define PLAYERSLOTS_H

// The runner slot associated with a base (0 is first, 3 is home).
int BaseToRunnerSlot(int base);

// The base a runner's field slot stands for: -1 for the batter (9), 0 to 3 for slots 10 to 13,
// else -1.
int RunnerSlotToBase(int slot);

#endif

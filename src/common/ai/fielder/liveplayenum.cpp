// Live-play selection helpers. The path follows the fielding unity object's enumeration
// diagnostic. The precise inner text bounds remain open.
#include "common/ai/fielder/liveplayenum.h"

#include "common/ai/fielder/fielderaiprivate.h"

// The highest-numbered runner slot with an eligible player, or -1 when there is none.
int FielderPlaySelection::FindLastEligibleRunnerSlot()
{
    for (int slot = 12; slot >= 9; --slot) {
        if (mPlay->mRunnerSelection.GetRunner(slot)->mPlayer)
            return slot;
    }
    return -1;
}

// Mode 4 always queues the same action code.
int FielderPlaySelection::ChooseMode4Action()
{
    return 0x42;
}

// Mode 3 selects an action by base, using the second base when none was recorded.
int FielderPlaySelection::ChooseMode3Action()
{
    int base = mPlay->mActionBase;
    if (base == -1)
        base = 1;

    if (mPlay->mActionTable != 1) {
        const int choices[4] = {63, 64, 65, 1};
        return choices[base];
    }

    const int choices[4] = {1, 60, 61, 62};
    return choices[base];
}

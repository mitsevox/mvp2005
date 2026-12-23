#include "unk/unk_800057D8.h"

#include "gamelib/gamelib.h"
#include "common/ai/general/basedirections.h"
#include <dolphin/os/OSReset.h>

// Allocates a session for the requested card slot through the backing allocator.
extern "C" cCardRecordSession* CreateCardRecordSession(int slot)
{
    return new ((cMemHeap*)0x100) cCardRecordSession(slot);
}

// Passes the hot-reset mode and the explicit boot-menu request to the OS.
extern "C" void HotResetToBootMenu()
{
    OSResetSystem(OS_RESET_HOTRESET, 1, TRUE);
}

// Reports whether the slot index falls within the GameCube session's supported range.
bool cCardRecordSession::SupportsCardSlot(int slot)
{
    return slot <= 0;
}

// Advances the active card operation and preserves its completion result.
void cCardRecordSession::PollCallback()
{
    if (mPollingCallback) {
        SetCallbackStatus(kCallbackIdle);
        (this->*mPollingCallback)();
        if (GetCallbackStatus() != kCallbackComplete) {
            SetCallbackStatus(mPollingCallback ? kCallbackPending : kCallbackIdle);
        }
    } else {
        SetCallbackStatus(kCallbackIdle);
    }
}

// An explicit block count already uses the GameCube card's units.
int cCardRecordSession::GetRequestedBlocks(int blocks)
{
    return blocks;
}

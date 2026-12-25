// Both SN maps identify the critical-section API in sserver.o.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

// The tick on which the timer clients last ran.
unsigned int gLastVariableTimerTick = 0;

void SNDSYSI_defaultmutexlock();
void SNDSYSI_defaultmutexunlock();

namespace Snd {

// How the sound system takes and gives back its lock. The game can put in its own.
void (*gMutexLockFn)() = SNDSYSI_defaultmutexlock;
void (*gMutexUnlockFn)() = SNDSYSI_defaultmutexunlock;

} // namespace Snd

// The clients the driver runs at a rate of its own, the tick it last asked for and its length.
CListDStack Snd::gVariableTimerList;
unsigned int lbl_8069CAD4;
float Snd::gVariableTimerPeriod;

// Runs variable-rate timer clients once per tick, allowing each to unlink itself.
void SNDSYSI_variabletimerservice() {
    unsigned int tick = lbl_8069CAD4;
    if (tick != gLastVariableTimerTick) {
        gLastVariableTimerTick = tick;
        CListDNode *next;
        for (CListDNode *node = Snd::gVariableTimerList.GetHead(); node; node = next) {
            Snd::VariableTimerClient *client = (Snd::VariableTimerClient *)node;
            next = node->GetNext();
            client->pClientFunc(client->pClientData);
        }
    }
}

// Acquires the platform mutex for the default sound-system lock hook.
void SNDSYSI_defaultmutexlock() {
    SNDI_mutexlock();
}

// Releases the platform mutex for the default sound-system unlock hook.
void SNDSYSI_defaultmutexunlock() {
    SNDI_mutexunlock();
}

// Holds the selected sound mutex while audio state is being changed.
void SNDSYS_entercritical() {
    Snd::gMutexLockFn();
    ++sndgs.incritical;
}

// Ends one nested sound critical section before releasing its mutex.
void SNDSYS_leavecritical() {
    --sndgs.incritical;
    Snd::gMutexUnlockFn();
}

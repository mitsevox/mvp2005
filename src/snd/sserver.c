// Both SN maps identify the critical-section API in sserver.o.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

extern unsigned int lbl_80625208;

// The clients the driver runs at a rate of its own, the tick it last asked for and its length.
CListDStack Snd::gVariableTimerList;
unsigned int lbl_8069CAD4;
float Snd::gVariableTimerPeriod;

// Runs variable-rate timer clients once per tick, allowing each to unlink itself.
void SNDSYSI_variabletimerservice() {
    unsigned int tick = lbl_8069CAD4;
    if (tick != lbl_80625208) {
        lbl_80625208 = tick;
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

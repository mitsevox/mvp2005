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

// Runs a hundred times a second: serves the clients, then moves every playing voice's pitch and volume along
// their curves. Stops a voice whose last volume step has ended.
void SNDSYSI_100hzserver() {
    int i;

    ++sndgs.audiotick;
    iSNDserve();
    for (i = 0; i < sndgs.numserverclients100hz; ++i) {
        sndgs.serverclient100hz[i]();
    }
    for (i = 0; i < sndgs.voicestotal; ++i) {
        CHANPUB *voice = &sndgs.chan[i];
        if (voice->status != 1) {
            continue;
        }
        if (voice->handle >= 0 && voice->ppitchlfo) {
            if (++voice->curpitchlfoentry >= voice->pitchlfolength) {
                voice->curpitchlfoentry = 0;
            }
            voice->detunepitch = 0;
            iSNDcalcpitch(i);
            SNDPLATFORM_setpitch(i);
        }
        int volumeChanged = 0;
        if (voice->pvollfo) {
            volumeChanged = 1;
            if (++voice->curvollfoentry >= voice->vollfolength) {
                voice->curvollfoentry = 0;
            }
        }
        if (voice->fadePer100Hz != 0.0f) {
            volumeChanged = 1;
            voice->programmedVol += voice->fadePer100Hz;
            if (voice->fadePer100Hz < 0.0f) {
                if (voice->programmedVol <= voice->fadeTargetVol) {
                    voice->programmedVol = voice->fadeTargetVol;
                    voice->fadePer100Hz = 0.0f;
                }
            } else if (voice->programmedVol >= voice->fadeTargetVol) {
                voice->programmedVol = voice->fadeTargetVol;
                voice->fadePer100Hz = 0.0f;
            }
            if (voice->programmedVol < 0.0f) {
                SNDstop(voice->handle);
                continue;
            }
        }
        --voice->envduration;
        if (voice->envpertick) {
            voice->envvol += voice->envpertick;
            volumeChanged = 1;
        }
        if (voice->envduration == 0) {
            if (++voice->curenvelope >= voice->numenvelopes) {
                SNDstop(voice->handle);
                continue;
            }
            ENVELOPE *step = &voice->paenvelope[voice->curenvelope];
            voice->envduration = step->duration;
            if (voice->envduration < 0) {
                voice->envduration = 0x7FFFFFFF;
            }
            voice->envpertick = ((step->targetvol << 16) - voice->envvol) / voice->envduration;
        }
        if (volumeChanged) {
            iSNDcalcvol(i);
            Snd::Hal::SetVol(i);
        }
    }
}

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

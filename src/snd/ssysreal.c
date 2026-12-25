// Both SN maps place these REAL sound hooks in ssysreal.o. Neighboring ownership remains provisional.
#include "snd/cmn/sndcmn.h"

extern "C" {
void SYNCTASK_add(int (*task)(int, int), int interval, int initialDelay);
void REAL_addexit(void (*callback)());
}

// Whether the sound task runs already.
extern "C" int gSoundTaskAdded = 0;

void SNDREAL_exithandler();

// Services sound clients on each REAL system task invocation.
int SNDREAL_systemtask(int, int) {
    SNDSYS_service();
    return 0;
}

// The REAL sound configuration discards abort messages.
void SNDREAL_abortmsg(char *) {
}

// Registers the sound task once and arranges for sound teardown at exit.
extern "C" int SNDSYS_vectortoreal() {
    sndgs.sso.vec.abortmsg = SNDREAL_abortmsg;
    if (!gSoundTaskAdded) {
        SYNCTASK_add(SNDREAL_systemtask, 0, 1);
        gSoundTaskAdded = 1;
    }
    REAL_addexit(SNDREAL_exithandler);
    return 0;
}

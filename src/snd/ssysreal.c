// Both SN maps place these REAL sound hooks in ssysreal.o. Neighboring ownership remains provisional.
#include "snd/cmn/sndcmn.h"

extern "C" {
int fn_80400C1C(int (*task)(int, int), int interval, int flags);
void fn_803B3E88();
void REAL_addexit(void (*callback)());
extern int lbl_80625460;
}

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
    if (!lbl_80625460) {
        fn_80400C1C(SNDREAL_systemtask, 0, 1);
        lbl_80625460 = 1;
    }
    REAL_addexit(fn_803B3E88);
    return 0;
}

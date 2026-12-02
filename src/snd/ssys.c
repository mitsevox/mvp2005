#include "snd/cmn/sndcmn.h"
#include "snd/ssys.h"

// Reports whether SND has completed initialization.
bool Snd::System::IsInited() {
    return sndgs.installed == 1;
}

// Restores the sound system and releases its reference to the caller's heap.
Snd::Result Snd::System::Restore() {
    SNDSYS_restore();
    lbl_8062543C = 0;
    return RESULT_OK;
}

// Both SN maps place the exit callback in sexithndl.o. The surrounding unit is provisional.
#include "snd/cmn/sndcmn.h"

// Restore the sound system when REAL invokes its registered shutdown callback.
void SNDREAL_exithandler()
{
    Snd::System::Restore();
}

// Apply the selected effect send to every channel sharing the sound handle.
int SNDfxlevel(int shandle, int bus, int level)
{
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            sndgs.chan[channel].pFxVolume[bus].fxLevel = (float)level * (1.0f / 127.0f);
            SNDPLATFORM_setfxlevel(channel, bus);
        }
    }
    return voice;
}

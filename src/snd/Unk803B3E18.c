// Both SN maps place the exit callback in sexithndl.o. The surrounding unit is provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// The angle of each source channel in 1/256 of a circle, by speaker arrangement (Snd::FoldDownTarget) and
// number of channels. The last block is for a sound with an angle of its own, which is added to these.
// The places of missing channels hold 1.
const signed char lbl_80609910[Snd::FOLDDOWNTARGET_MAX + 1][6][6] = {
    {
        {0, 1, 1, 1, 1, 1},
        {0, 0, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {0, 0, 0, 0, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {0, 0, 0, 0, 0, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {-64, 64, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-64, 64, -64, 64, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-64, 0, 64, -64, 64, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {-32, 32, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 32, -96, 96, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 0, 32, -96, 96, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {-32, 32, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 32, -96, 96, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 0, 32, -96, 96, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {-32, 32, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 32, -96, 96, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {-32, 0, 32, -96, 96, 0},
    },
};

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

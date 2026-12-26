// Both SN maps place the exit callback in sexithndl.o. The surrounding unit is provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// The angle of each source channel in 1/256 of a circle, by speaker arrangement (Snd::FoldDownTarget) and
// number of channels. The places of missing channels hold 1.
const unsigned char lbl_80609910[Snd::FOLDDOWNTARGET_MAX][6][6] = {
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
        {192, 64, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {192, 64, 192, 64, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {192, 0, 64, 192, 64, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {224, 32, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {224, 32, 160, 96, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {224, 0, 32, 160, 96, 0},
    },
    {
        {0, 1, 1, 1, 1, 1},
        {224, 32, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {224, 32, 160, 96, 1, 1},
        {1, 1, 1, 1, 1, 1},
        {224, 0, 32, 160, 96, 0},
    },
};

// The same angles for a sound that was turned as a whole: that angle is added to these.
const unsigned char lbl_806099A0[6][6] = {
    {0, 1, 1, 1, 1, 1},
    {224, 32, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1},
    {224, 32, 160, 96, 1, 1},
    {1, 1, 1, 1, 1, 1},
    {224, 0, 32, 160, 96, 0},
};

// Gives each voice of a sound the usual angle of its channel.
void Snd::Util::SetDefaultAzimuths(CHANPUB *pVoice) {
    const unsigned char *azimuths = lbl_80609910[gFoldDownTarget][pVoice->numchan - 1];
    for (int i = 0; i < pVoice->numchan; ++i) {
        CHANPUB *channel = &sndgs.chan[pVoice->voices[i]];
        channel->azimuth = azimuths[i] << 8;
    }
}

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

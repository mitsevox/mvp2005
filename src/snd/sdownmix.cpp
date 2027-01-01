// The angles that the channels of a sound come from.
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

// For one to six channels, the place of each speaker in a stream. -128 is a speaker without one. No code
// reads it.
signed char gUnusedStreamSpeakers[6][6] = {
    {-128, -128, -128, -128, -128, -128},
    {2, 1, -128, -128, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {2, 4, 3, 1, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {0, 2, 4, 3, 1, 5},
};

// Gives each voice of a sound the usual angle of its channel.
void Snd::Util::SetDefaultAzimuths(CHANPUB *pVoice) {
    const unsigned char *azimuths = lbl_80609910[gFoldDownTarget][pVoice->numchan - 1];
    for (int i = 0; i < pVoice->numchan; ++i) {
        CHANPUB *channel = &sndgs.chan[pVoice->voices[i]];
        channel->azimuth = azimuths[i] << 8;
    }
}

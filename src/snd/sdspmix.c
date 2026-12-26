// Keeps the hardware mixer's gains for each voice.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"
#include "snd/cmn/sndarammem.h"
#include "snd/satospkr.h"

#include <dolphin/ai.h>
#include <string.h>

enum {
    SNDDRV_MIX_RAMP_FRAMES = 320 // Two blocks of sound, the time from one update to the next.
};

// The bits of AXPB::mixerCtrl. Each says that the hardware mixer has to add one of the voice's outputs.
enum {
    MIXCTRL_LEFT = 0x1,
    MIXCTRL_RIGHT = 0x2,
    MIXCTRL_SURROUND = 0x4,
    MIXCTRL_RAMP = 0x8,
    MIXCTRL_AUXA_LEFT = 0x10,
    MIXCTRL_AUXA_RIGHT = 0x20,
    MIXCTRL_AUXA_RAMP = 0x40,
    MIXCTRL_AUXA_SURROUND = 0x80,
    MIXCTRL_AUXA_SURROUND_RAMP = 0x100,
    MIXCTRL_AUXB_LEFT = 0x200,
    MIXCTRL_AUXB_RIGHT = 0x400,
    MIXCTRL_AUXB_RAMP = 0x800,
    MIXCTRL_AUXB_SURROUND = 0x1000,
    MIXCTRL_AUXB_SURROUND_RAMP = 0x2000,
    MIXCTRL_PROLOGIC2 = 0x4000
};

// How loud a sound is in the four speakers (front left, front right, back left, back right), by its
// angle in 256 steps.
unsigned short gPanVolumes[256][4] = {
    {23170, 23170, 0, 0}, {22719, 23612, 0, 0}, {22259, 24047, 0, 0}, {21789, 24473, 0, 0},
    {21310, 24891, 0, 0}, {20820, 25302, 0, 0}, {20320, 25706, 0, 0}, {19807, 26103, 0, 0},
    {19283, 26493, 0, 0}, {18745, 26876, 0, 0}, {18194, 27252, 0, 0}, {17628, 27621, 0, 0},
    {17047, 27984, 0, 0}, {16450, 28339, 0, 0}, {15835, 28687, 0, 0}, {15202, 29028, 0, 0},
    {14549, 29360, 0, 0}, {13875, 29685, 0, 0}, {13179, 30000, 0, 0}, {12459, 30306, 0, 0},
    {11714, 30602, 0, 0}, {10942, 30886, 0, 0}, {10141, 31159, 0, 0}, {9308, 31417, 0, 0},
    {8443, 31661, 0, 0}, {7542, 31888, 0, 0}, {6603, 32095, 0, 0}, {5623, 32281, 0, 0},
    {4599, 32443, 0, 0}, {3529, 32577, 0, 0}, {2408, 32679, 0, 0}, {1232, 32744, 0, 0},
    {0, 32767, 0, 0}, {0, 32744, 604, 1074}, {0, 32679, 1180, 2098}, {0, 32577, 1729, 3076},
    {0, 32443, 2254, 4009}, {0, 32281, 2756, 4901}, {0, 32095, 3236, 5755}, {0, 31888, 3696, 6574},
    {0, 31661, 4138, 7359}, {0, 31417, 4562, 8113}, {0, 31159, 4970, 8839}, {0, 30886, 5363, 9537},
    {0, 30602, 5742, 10210}, {0, 30306, 6107, 10860}, {0, 30000, 6460, 11487}, {0, 29685, 6801, 12094},
    {0, 29360, 7131, 12681}, {0, 29028, 7451, 13250}, {0, 28687, 7761, 13802}, {0, 28339, 8063, 14338},
    {0, 27984, 8356, 14859}, {0, 27621, 8640, 15365}, {0, 27252, 8918, 15858}, {0, 26876, 9188, 16339},
    {0, 26493, 9451, 16807}, {0, 26103, 9708, 17265}, {0, 25706, 9960, 17711}, {0, 25302, 10205, 18148},
    {0, 24891, 10445, 18575}, {0, 24473, 10680, 18992}, {0, 24047, 10910, 19402}, {0, 23612, 11136, 19803},
    {0, 23170, 11357, 20196}, {0, 22719, 11573, 20581}, {0, 22259, 11786, 20960}, {0, 21789, 11995, 21331},
    {0, 21310, 12200, 21696}, {0, 20820, 12402, 22054}, {0, 20320, 12600, 22406}, {0, 19807, 12794, 22752},
    {0, 19283, 12985, 23092}, {0, 18745, 13173, 23426}, {0, 18194, 13357, 23754}, {0, 17628, 13539, 24076},
    {0, 17047, 13716, 24392}, {0, 16450, 13890, 24701}, {0, 15835, 14061, 25005}, {0, 15202, 14228, 25301},
    {0, 14549, 14391, 25591}, {0, 13875, 14550, 25874}, {0, 13179, 14704, 26149}, {0, 12459, 14854, 26416},
    {0, 11714, 14999, 26674}, {0, 10942, 15139, 26922}, {0, 10141, 15272, 27159}, {0, 9308, 15399, 27384},
    {0, 8443, 15519, 27597}, {0, 7542, 15630, 27794}, {0, 6603, 15731, 27975}, {0, 5623, 15823, 28137},
    {0, 4599, 15902, 28278}, {0, 3529, 15967, 28395}, {0, 2408, 16017, 28484}, {0, 1232, 16050, 28541},
    {0, 0, 16061, 28561}, {0, 0, 16433, 28349}, {0, 0, 16786, 28141}, {0, 0, 17121, 27939},
    {0, 0, 17440, 27741}, {0, 0, 17744, 27547}, {0, 0, 18035, 27358}, {0, 0, 18313, 27172},
    {0, 0, 18580, 26990}, {0, 0, 18837, 26812}, {0, 0, 19084, 26636}, {0, 0, 19322, 26464},
    {0, 0, 19553, 26294}, {0, 0, 19776, 26127}, {0, 0, 19992, 25962}, {0, 0, 20202, 25799},
    {0, 0, 20406, 25638}, {0, 0, 20605, 25478}, {0, 0, 20799, 25320}, {0, 0, 20988, 25164},
    {0, 0, 21173, 25008}, {0, 0, 21354, 24853}, {0, 0, 21532, 24700}, {0, 0, 21706, 24547},
    {0, 0, 21878, 24394}, {0, 0, 22046, 24242}, {0, 0, 22212, 24089}, {0, 0, 22376, 23937},
    {0, 0, 22538, 23785}, {0, 0, 22698, 23632}, {0, 0, 22857, 23479}, {0, 0, 23014, 23325},
    {0, 0, 23170, 23170}, {0, 0, 23325, 23014}, {0, 0, 23479, 22857}, {0, 0, 23632, 22698},
    {0, 0, 23785, 22538}, {0, 0, 23937, 22376}, {0, 0, 24089, 22212}, {0, 0, 24242, 22046},
    {0, 0, 24394, 21878}, {0, 0, 24547, 21706}, {0, 0, 24700, 21532}, {0, 0, 24853, 21354},
    {0, 0, 25008, 21173}, {0, 0, 25164, 20988}, {0, 0, 25320, 20799}, {0, 0, 25478, 20605},
    {0, 0, 25638, 20406}, {0, 0, 25799, 20202}, {0, 0, 25962, 19992}, {0, 0, 26127, 19776},
    {0, 0, 26294, 19553}, {0, 0, 26464, 19322}, {0, 0, 26636, 19084}, {0, 0, 26812, 18837},
    {0, 0, 26990, 18580}, {0, 0, 27172, 18313}, {0, 0, 27358, 18035}, {0, 0, 27547, 17744},
    {0, 0, 27741, 17440}, {0, 0, 27939, 17121}, {0, 0, 28141, 16786}, {0, 0, 28349, 16433},
    {0, 0, 28561, 16061}, {1232, 0, 28541, 16050}, {2408, 0, 28484, 16017}, {3529, 0, 28395, 15967},
    {4599, 0, 28278, 15902}, {5623, 0, 28138, 15823}, {6603, 0, 27975, 15731}, {7542, 0, 27794, 15630},
    {8443, 0, 27597, 15519}, {9308, 0, 27384, 15399}, {10141, 0, 27159, 15272}, {10942, 0, 26922, 15139},
    {11714, 0, 26674, 14999}, {12459, 0, 26416, 14854}, {13179, 0, 26149, 14704}, {13875, 0, 25874, 14550},
    {14549, 0, 25591, 14391}, {15202, 0, 25301, 14228}, {15835, 0, 25005, 14061}, {16450, 0, 24701, 13890},
    {17047, 0, 24392, 13716}, {17628, 0, 24076, 13539}, {18194, 0, 23754, 13357}, {18745, 0, 23426, 13173},
    {19283, 0, 23092, 12985}, {19807, 0, 22752, 12794}, {20320, 0, 22406, 12600}, {20820, 0, 22054, 12402},
    {21310, 0, 21696, 12200}, {21789, 0, 21331, 11995}, {22259, 0, 20960, 11786}, {22719, 0, 20581, 11573},
    {23170, 0, 20196, 11357}, {23612, 0, 19803, 11136}, {24047, 0, 19402, 10910}, {24473, 0, 18992, 10680},
    {24891, 0, 18575, 10445}, {25302, 0, 18148, 10205}, {25706, 0, 17711, 9959}, {26103, 0, 17265, 9708},
    {26493, 0, 16807, 9451}, {26876, 0, 16339, 9188}, {27252, 0, 15858, 8918}, {27621, 0, 15365, 8640},
    {27984, 0, 14859, 8356}, {28339, 0, 14338, 8063}, {28687, 0, 13802, 7761}, {29028, 0, 13250, 7451},
    {29360, 0, 12681, 7131}, {29685, 0, 12094, 6801}, {30000, 0, 11487, 6460}, {30306, 0, 10860, 6107},
    {30602, 0, 10210, 5742}, {30886, 0, 9537, 5363}, {31159, 0, 8839, 4970}, {31417, 0, 8113, 4562},
    {31661, 0, 7359, 4138}, {31888, 0, 6574, 3696}, {32095, 0, 5755, 3236}, {32281, 0, 4901, 2756},
    {32443, 0, 4009, 2254}, {32577, 0, 3076, 1729}, {32679, 0, 2098, 1180}, {32744, 0, 1074, 604},
    {32768, 0, 0, 0}, {32744, 1232, 0, 0}, {32679, 2408, 0, 0}, {32577, 3529, 0, 0},
    {32443, 4599, 0, 0}, {32281, 5623, 0, 0}, {32095, 6603, 0, 0}, {31888, 7542, 0, 0},
    {31661, 8443, 0, 0}, {31417, 9308, 0, 0}, {31159, 10141, 0, 0}, {30886, 10942, 0, 0},
    {30602, 11714, 0, 0}, {30306, 12459, 0, 0}, {30000, 13179, 0, 0}, {29685, 13875, 0, 0},
    {29360, 14549, 0, 0}, {29028, 15202, 0, 0}, {28687, 15835, 0, 0}, {28339, 16450, 0, 0},
    {27984, 17047, 0, 0}, {27621, 17628, 0, 0}, {27252, 18194, 0, 0}, {26876, 18745, 0, 0},
    {26493, 19283, 0, 0}, {26103, 19807, 0, 0}, {25706, 20320, 0, 0}, {25302, 20820, 0, 0},
    {24891, 21310, 0, 0}, {24473, 21789, 0, 0}, {24047, 22259, 0, 0}, {23612, 22719, 0, 0},
};

// The gains of the hardware's 64 voices, and the speaker mode they are worked out for.
SNDDRVMIXCHANNEL lbl_8069CBC4[64];

int lbl_8069E1C4;

// Zeros the current mixer gains and flags the channel for its initial updates.
void SNDDRV_DSPMixerResetChannel(SNDDRVMIXCHANNEL *channel) {
    channel->state = SNDDRV_MIX_NEW_PAN | SNDDRV_MIX_NEW_VOLUME;
    channel->volume = 0;
    channel->unk0C = 0;
    channel->unk10 = 0;
    channel->left = channel->right = channel->surround = channel->auxALeft =
        channel->auxARight = channel->auxASurround = channel->auxBLeft = channel->auxBRight = channel->auxBSurround = 0;
    channel->currentVolume = 0;
}

// Queues the levels of the speakers for the next mixer update. Pro Logic II sends the two rear speakers
// through the second effects bus.
void SNDDRV_DSPMixerSetPan(_AXVPB *voice, float *levels, unsigned short azimuth, int isLfe) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[voice->index];
    if (lbl_8069E1C4 == 4) {
        int angle = azimuth >> 8;
        if (!isLfe) {
            channel->newRight = gPanVolumes[angle][1];
            channel->newAuxBRight = gPanVolumes[angle][3];
            channel->newAuxBLeft = gPanVolumes[angle][2];
            channel->newLeft = gPanVolumes[angle][0];
        } else {
            channel->newRight = channel->newAuxBRight = channel->newAuxBLeft = channel->newLeft = 0;
        }
    } else {
        channel->newRight = (int)(levels[0] * 32767.0f);
        channel->newLeft = (int)(levels[1] * 32767.0f);
    }
    channel->state |= SNDDRV_MIX_NEW_PAN;
}

// Updates the requested effect bus gains for the active speaker configuration.
void SNDDRV_DSPMixerSetAuxBus(_AXVPB *voice, unsigned short gain, int bus) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[voice->index];
    if (bus == 1) {
        channel->newAuxARight = gain;
        channel->newAuxALeft = gain;
        if (lbl_8069E1C4 == 4) {
            channel->newAuxASurround = gain;
            channel->newAuxBSurround = gain;
        }
    } else if (bus == 2) {
        channel->newAuxBRight = gain;
        channel->newAuxBLeft = gain;
        if (lbl_8069E1C4 == 3) {
            channel->newAuxBSurround = gain;
        }
    }
    channel->state |= SNDDRV_MIX_NEW_PAN;
}

// Resets mixer levels across all slots before selecting the output speaker mode.
void SNDDRV_DSPMixerInit(int mode) {
    for (int i = 0; i < 64; ++i) {
        SNDDRV_DSPMixerResetChannel(&lbl_8069CBC4[i]);
    }
    lbl_8069E1C4 = mode;
}

// Gives a new hardware voice its first levels at once, without a ramp. No caller's level for the
// second effects bus is used.
void SNDDRV_DSPMixerInitChannel(_AXVPB *voice, unsigned long flags, int volume, unsigned short auxA,
                                unsigned short, float *levels, unsigned short azimuth, int isLfe) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[voice->index];
    unsigned short control = 0;
    channel->voice = voice;
    channel->state = flags & SNDDRV_MIX_MUTED;
    channel->volume = volume;
    SNDDRV_DSPMixerSetAuxBus(voice, auxA, 1);
    channel->auxALeft = channel->newAuxALeft;
    channel->auxARight = channel->newAuxARight;
    channel->auxASurround = channel->newAuxASurround;
    SNDDRV_DSPMixerSetPan(voice, levels, azimuth, isLfe);
    channel->left = channel->newLeft;
    channel->right = channel->newRight;
    channel->auxBLeft = channel->newAuxBLeft;
    channel->auxBRight = channel->newAuxBRight;
    if (channel->state & SNDDRV_MIX_MUTED) {
        channel->currentVolume = 0;
    } else {
        channel->currentVolume = volume;
    }
    int interrupts = OSDisableInterrupts();
    voice->pb.ve.currentVolume = channel->currentVolume;
    voice->pb.ve.currentDelta = 0;
    voice->pb.mix.vL = channel->left;
    if (voice->pb.mix.vL) {
        control |= MIXCTRL_LEFT;
    }
    voice->pb.mix.vDeltaL = 0;
    voice->pb.mix.vR = channel->right;
    if (voice->pb.mix.vR) {
        control |= MIXCTRL_RIGHT;
    }
    voice->pb.mix.vDeltaR = 0;
    voice->pb.mix.vAuxAL = channel->auxALeft;
    if (voice->pb.mix.vAuxAL) {
        control |= MIXCTRL_AUXA_LEFT;
    }
    voice->pb.mix.vDeltaAuxAL = 0;
    voice->pb.mix.vAuxAR = channel->auxARight;
    if (voice->pb.mix.vAuxAR) {
        control |= MIXCTRL_AUXA_RIGHT;
    }
    voice->pb.mix.vDeltaAuxAR = 0;
    voice->pb.mix.vAuxBL = channel->auxBLeft;
    if (voice->pb.mix.vAuxBL) {
        control |= MIXCTRL_AUXB_LEFT;
    }
    voice->pb.mix.vDeltaAuxBL = 0;
    voice->pb.mix.vAuxBR = channel->auxBRight;
    if (voice->pb.mix.vAuxBR) {
        control |= MIXCTRL_AUXB_RIGHT;
    }
    voice->pb.mix.vDeltaAuxBR = 0;
    voice->pb.mix.vAuxBS = channel->auxBSurround;
    if (voice->pb.mix.vAuxBS) {
        control |= MIXCTRL_AUXB_SURROUND;
    }
    voice->pb.mix.vDeltaAuxBS = 0;
    voice->pb.mix.vS = channel->surround;
    if (voice->pb.mix.vS) {
        control |= MIXCTRL_SURROUND;
    }
    voice->pb.mix.vDeltaS = 0;
    voice->pb.mix.vAuxAS = channel->auxASurround;
    if (voice->pb.mix.vAuxAS) {
        control |= MIXCTRL_AUXA_SURROUND;
    }
    voice->pb.mix.vDeltaAuxAS = 0;
    voice->pb.mixerCtrl = control;
    voice->sync |= AX_SYNC_FLAG_COPYVOL | AX_SYNC_FLAG_COPYAXPBMIX | AX_SYNC_FLAG_COPYMXRCTRL;
    OSRestoreInterrupts(interrupts);
}

// Removes the voice from the mixer update slots.
void SNDDRV_DSPMixerReleaseChannel(_AXVPB *voice) {
    lbl_8069CBC4[voice->index].voice = 0;
}

// Queues a new voice volume for the next mixer update.
void SNDDRV_DSPMixerSetVol(_AXVPB *voice, int volume) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[voice->index];
    channel->volume = volume;
    channel->state |= SNDDRV_MIX_NEW_VOLUME;
}

// Sends the queued levels of all voices to the hardware. A new pan is sent as a step for each sample,
// so the sound moves from the old levels to the new ones without a click.
void SNDDRV_DSPMixerUpdate() {
    for (int i = 0; i < 64; ++i) {
        SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[i];
        _AXVPB *voice = channel->voice;
        int volumeChanged = 0;
        int panChanged = 0;
        if (voice) {
            unsigned short control = 0;
            if (channel->state & SNDDRV_MIX_SETTLE_VOLUME) {
                channel->currentVolume = channel->newVolume;
                channel->state &= ~SNDDRV_MIX_SETTLE_VOLUME;
                volumeChanged = 1;
            }
            if (channel->state & SNDDRV_MIX_NEW_VOLUME) {
                if (channel->state & SNDDRV_MIX_MUTED) {
                    channel->newVolume = 0;
                } else {
                    channel->newVolume = channel->volume;
                }
                channel->state &= ~SNDDRV_MIX_NEW_VOLUME;
                channel->state |= SNDDRV_MIX_SETTLE_VOLUME;
                volumeChanged = 1;
            }
            if (channel->state & SNDDRV_MIX_SETTLE_PAN) {
                channel->left = channel->newLeft;
                channel->right = channel->newRight;
                channel->surround = channel->newSurround;
                channel->auxALeft = channel->newAuxALeft;
                channel->auxARight = channel->newAuxARight;
                channel->auxASurround = channel->newAuxASurround;
                channel->auxBLeft = channel->newAuxBLeft;
                channel->auxBRight = channel->newAuxBRight;
                channel->auxBSurround = channel->newAuxBSurround;
                channel->state &= ~SNDDRV_MIX_SETTLE_PAN;
                panChanged = 1;
            }
            if (channel->state & SNDDRV_MIX_NEW_PAN) {
                channel->state &= ~SNDDRV_MIX_NEW_PAN;
                channel->state |= SNDDRV_MIX_SETTLE_PAN;
                panChanged = 1;
            }
            if (volumeChanged && voice) {
                voice->pb.ve.currentVolume = channel->newVolume;
                voice->pb.ve.currentDelta = 0;
                voice->sync |= AX_SYNC_FLAG_COPYVOL;
            }
            if (panChanged) {
                voice->pb.mix.vL = channel->left;
                if (voice->pb.mix.vL) {
                    control |= MIXCTRL_LEFT;
                }
                voice->pb.mix.vDeltaL = (channel->newLeft - channel->left) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaL) {
                    control |= MIXCTRL_RAMP;
                }
                voice->pb.mix.vR = channel->right;
                if (voice->pb.mix.vR) {
                    control |= MIXCTRL_RIGHT;
                }
                voice->pb.mix.vDeltaR = (channel->newRight - channel->right) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaR) {
                    control |= MIXCTRL_RAMP;
                }
                voice->pb.mix.vAuxAL = channel->auxALeft;
                if (voice->pb.mix.vAuxAL) {
                    control |= MIXCTRL_AUXA_LEFT;
                }
                voice->pb.mix.vDeltaAuxAL = (channel->newAuxALeft - channel->auxALeft) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxAL) {
                    control |= MIXCTRL_AUXA_RAMP;
                }
                voice->pb.mix.vAuxAR = channel->auxARight;
                if (voice->pb.mix.vAuxAR) {
                    control |= MIXCTRL_AUXA_RIGHT;
                }
                voice->pb.mix.vDeltaAuxAR = (channel->newAuxARight - channel->auxARight) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxAR) {
                    control |= MIXCTRL_AUXA_RAMP;
                }
                voice->pb.mix.vAuxBL = channel->auxBLeft;
                if (voice->pb.mix.vAuxBL) {
                    control |= MIXCTRL_AUXB_LEFT;
                }
                voice->pb.mix.vDeltaAuxBL = (channel->newAuxBLeft - channel->auxBLeft) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxBL) {
                    control |= MIXCTRL_AUXB_RAMP;
                }
                voice->pb.mix.vAuxBR = channel->auxBRight;
                if (voice->pb.mix.vAuxBR) {
                    control |= MIXCTRL_AUXB_RIGHT;
                }
                voice->pb.mix.vDeltaAuxBR = (channel->newAuxBRight - channel->auxBRight) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxBR) {
                    control |= MIXCTRL_AUXB_RAMP;
                }
                voice->pb.mix.vAuxBS = channel->auxBSurround;
                if (voice->pb.mix.vAuxBS) {
                    control |= MIXCTRL_AUXB_SURROUND;
                }
                voice->pb.mix.vDeltaAuxBS = (channel->newAuxBSurround - channel->auxBSurround) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxBS) {
                    control |= MIXCTRL_AUXB_SURROUND_RAMP;
                }
                voice->pb.mix.vS = channel->surround;
                if (voice->pb.mix.vS) {
                    control |= MIXCTRL_SURROUND;
                }
                voice->pb.mix.vDeltaS = (channel->newSurround - channel->surround) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaS) {
                    control |= MIXCTRL_RAMP;
                }
                voice->pb.mix.vAuxAS = channel->auxASurround;
                if (voice->pb.mix.vAuxAS) {
                    control |= MIXCTRL_AUXA_SURROUND;
                }
                voice->pb.mix.vDeltaAuxAS = (channel->newAuxASurround - channel->auxASurround) / SNDDRV_MIX_RAMP_FRAMES;
                if (voice->pb.mix.vDeltaAuxAS) {
                    control |= MIXCTRL_AUXA_SURROUND_RAMP;
                }
                if (sndgs.sso.set.outputchannels == 4) {
                    control |= MIXCTRL_PROLOGIC2;
                }
                voice->pb.mixerCtrl = control;
                voice->sync |= AX_SYNC_FLAG_COPYAXPBMIX | AX_SYNC_FLAG_COPYMXRCTRL;
            }
        }
    }
}

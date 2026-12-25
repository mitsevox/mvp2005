#include "snd/cmn/snddrv.h"

// The gains of the hardware's 64 voices, and the speaker mode they are worked out for.
SNDDRVMIXCHANNEL lbl_8069CBC4[64];
int lbl_8069E1C4;

// Zeros the current mixer gains and flags the channel for its initial updates.
void SNDDRV_DSPMixerResetChannel(SNDDRVMIXCHANNEL *channel) {
    channel->pending = 0x50000000;
    channel->volume = 0;
    channel->unk0C = 0;
    channel->unk10 = 0;
    channel->left = channel->right = channel->surround = channel->auxALeft =
        channel->auxARight = channel->auxASurround = channel->auxBLeft = channel->auxBRight = channel->auxBSurround = 0;
    channel->currentVolume = 0;
}

// Updates the requested effect bus gains for the active speaker configuration.
void SNDDRV_DSPMixerSetAuxBus(_AXVPB *voice, unsigned short gain, int bus) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[((SNDDRVAXCURSOR *)voice)->index];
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
    channel->pending |= 0x40000000;
}

// Resets mixer levels across all slots before selecting the output speaker mode.
void SNDDRV_DSPMixerInit(int mode) {
    for (int i = 0; i < 64; ++i) {
        SNDDRV_DSPMixerResetChannel(&lbl_8069CBC4[i]);
    }
    lbl_8069E1C4 = mode;
}

// Removes the voice from the mixer update slots.
void SNDDRV_DSPMixerReleaseChannel(_AXVPB *voice) {
    lbl_8069CBC4[((SNDDRVAXCURSOR *)voice)->index].voice = 0;
}

// Queues a new voice volume for the next mixer update.
void SNDDRV_DSPMixerSetVol(_AXVPB *voice, int volume) {
    SNDDRVMIXCHANNEL *channel = &lbl_8069CBC4[((SNDDRVAXCURSOR *)voice)->index];
    channel->volume = volume;
    channel->pending |= 0x10000000;
}

#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

// The gains of the hardware's 64 voices, and the speaker mode they are worked out for.
SNDDRVMIXCHANNEL lbl_8069CBC4[64];
int lbl_8069E1C4;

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

// Sets the volume of every channel of a playing sound and stops any fade on it.
int SNDvol(int shandle, int vol) {
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        float volume = vol * (1.0f / 127.0f);
        int key = -1;
        while (iSNDpatchkey(voice, &key)) {
            CHANPUB *master = &sndgs.chan[key];
            int changed = 0;
            int i;
            for (i = 0; i < master->numchan; ++i) {
                int index = master->voices[i];
                CHANPUB *channel = &sndgs.chan[index];
                channel->fadePer100Hz = 0.0f;
                if (channel->programmedVol != volume) {
                    channel->programmedVol = volume;
                    iSNDcalcvol(index);
                    changed = 1;
                    Snd::Hal::SetVol(index);
                }
            }
            if (changed) {
                if (master->rendermode & SND_PLAYLOC_MAINCPU) {
                    for (i = 0; i < lbl_80625448; ++i) {
                        SNDPLATFORM_setfxlevel(voice, i);
                    }
                } else {
                    SNDPLATFORM_setfxlevel(voice, 0);
                }
            }
        }
    }
    return voice;
}

// Sends a voice's level on one effects bus to the hardware or the software mixer. The channel for low
// sounds has no effects.
int SNDPLATFORM_setfxlevel(int voice, int bus) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        float gain = channel->finalvol * channel->pFxVolume[bus].fxLevel;
        for (int i = 0; i < channel->numchan; ++i) {
            if (i == Snd::CHANNEL_LFE) {
                gain = 0.0f;
            }
            SNDDRV_DSPMixerSetAuxBus(lbl_8069E200.voices[channel->voices[i]].axvoice, (int)(gain * 32767.0f), 1);
        }
    } else if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        float gain = channel->finalvol * channel->pFxVolume[bus].fxLevel;
        for (int i = 0; i < channel->numchan; ++i) {
            if (i == Snd::CHANNEL_LFE) {
                gain = 0.0f;
            }
            SNDMIX_setwetgain(channel->voices[i] - sndgs.sso.set.voicesdsp, bus, gain);
        }
    } else {
        return SNDERR_UNSUPPORTED;
    }
    return 0;
}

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
            channel->newRight = lbl_80625468[angle][1];
            channel->newAuxBRight = lbl_80625468[angle][3];
            channel->newAuxBLeft = lbl_80625468[angle][2];
            channel->newLeft = lbl_80625468[angle][0];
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

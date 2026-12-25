#include <string.h>

#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "snd/ssys.h"

// Whether the options have their defaults.
int gOptionsReady = 0;
// The outputs that the console has.
int gOutputCaps = 0;

float lbl_8069CBA8[5];
unsigned char lbl_8069CBBC;
Snd::FoldDownTarget Snd::gFoldDownTarget;

// Copies the current options, initializing defaults and output capabilities the first time.
int SNDSYS_getopts(SNDSYSOPTS *opts) {
    if (!gOptionsReady) {
        sndgs.sso.set.maxbanks = 16;
        sndgs.sso.set.sndheapthreshold = 90;
        sndgs.sso.set.stealequalpriorityvoices = 1;
        sndgs.sso.set.compatibility = 0;
        sndgs.sso.set.updateperiod = -1.0f;
        sndgs.prevset = sndgs.sso.set;
        gOutputCaps = SNDPLATFORM_outputcaps();
        gOptionsReady = 1;
    }
    *opts = sndgs.sso;
    return gOutputCaps;
}

// Applies the requested settings and retains the resulting output configuration.
int SNDSYS_setopts(SNDSYSOPTS *opts) {
    sndgs.sso.set = opts->set;
    sndgs.sso.vec = opts->vec;
    SNDPLATFORM_outputset();
    sndgs.prevset = sndgs.sso.set;
    return 0;
}

// Allocates the voice table and its per-output effects levels from the audio heap.
int SNDSYSI_chanpubinit() {
    int voiceCount = sndgs.voicestotal;
    int allocationSize = voiceCount * sizeof(CHANPUB) + (voiceCount * sizeof(FXVOLUME)) * gFxBusCount;
    sndgs.chan = (CHANPUB *)SNDMEMI_allocz(allocationSize);
    memset(sndgs.chan, 0, allocationSize);

    FXVOLUME *volume = (FXVOLUME *)(sndgs.chan + sndgs.voicestotal);
    for (int voice = 0; voice < sndgs.voicestotal; ++voice) {
        sndgs.chan[voice].pFxVolume = volume;
        for (int channel = 0; channel < gFxBusCount; ++channel) {
            sndgs.chan[voice].pFxVolume[channel].fxLevel = 1.0f;
        }
        volume += gFxBusCount;
    }
    return 0;
}

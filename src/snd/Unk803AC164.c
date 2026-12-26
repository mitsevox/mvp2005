#include <string.h>

#include "snd/cmn/snddrv.h"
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

// Chooses the memory for the sound heap, or for the driver's pool in ARAM.
Snd::Result Snd::Memory::SetHeap(Device device, void *address, int size) {
    switch (device) {
    case DEVICE_MAIN:
        gSoundHeap = address;
        lbl_8069CBA4 = size;
        break;
    case DEVICE_HARDWARE: {
        SNDSYSOPTS options;
        SNDI_getopts(&options);
        options.set.arampooladdr = (unsigned int)address;
        options.set.arampoolsize = size;
        SNDI_setopts(&options);
        break;
    }
    default:
        return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}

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

// Allocates the voice table and its levels for each effects bus from the audio heap.
int SNDSYSI_chanpubinit() {
    int voiceCount = sndgs.voicestotal;
    int allocationSize = voiceCount * sizeof(CHANPUB) + (voiceCount * sizeof(FXVOLUME)) * gFxBusCount;
    sndgs.chan = (CHANPUB *)SNDMEMI_allocz(allocationSize);
    memset(sndgs.chan, 0, allocationSize);

    FXVOLUME *volume = (FXVOLUME *)(sndgs.chan + sndgs.voicestotal);
    for (int voice = 0; voice < sndgs.voicestotal; ++voice) {
        sndgs.chan[voice].pFxVolume = volume;
        for (int bus = 0; bus < gFxBusCount; ++bus) {
            sndgs.chan[voice].pFxVolume[bus].fxLevel = 1.0f;
        }
        volume += gFxBusCount;
    }
    return 0;
}

// Brings the sound system up in the given heap. Does nothing when it is up already.
int SNDSYSI_init(void *heap, int heapSize, int) {
    int result;

    // The text with the author and version of the library starts with an S already. The store changes nothing, and
    // probably keeps the text in the program.
    gSoundVersion[0] = 'S';
    if (sndgs.installed) {
        return SND_OK;
    }
    memset(heap, 0, heapSize);
    SNDMEMI_init(heap, heapSize);
    if (!sndgs.voicestotal) {
        result = SNDSYS_getopts(&sndgs.sso);
        if (result < 0) {
            return result;
        }
        SNDSYS_setopts(&sndgs.sso);
    }
    SNDI_randomseed(sndgs.sso.set.randomseed);
    SNDI_mutexalloc();
    sndgs.installed = 1;
    SNDSYS_entercritical();
    SNDSYSI_chanpubinit();
    sndgs.banklist = (BANKLIST *)SNDMEMI_allocz(sndgs.sso.set.maxbanks * sizeof(BANKLIST));
    SNDSYS_leavecritical();
    sndgs.audiotick = 0;
    sndgs.numuserdataclients = 0;
    sndgs.numserverclients100hz = 0;
    sndgs.numserverclients = 0;
    Snd::gMasterVol = 1.0f;
    result = SNDPLATFORM_init(STARTMODE_FULL);
    if (result < 0) {
        SNDPLATFORM_restore(STARTMODE_FULL);
        SNDI_mutexfree();
        sndgs.installed = 0;
        return result;
    }
    lbl_8069CBBC = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    SNDI_spkrconfig();
    SNDI_precalcaztospkrvol();
    return SND_OK;
}

// Takes the sound system down: its clients first, then the driver, its memory and its mutex.
int SNDSYS_restore() {
    if (!Snd::System::IsInited()) {
        return SNDERR_NOT_INITED;
    }
    if (sndgs.aemsrestore) {
        sndgs.aemsrestore();
    }
    if (sndgs.aemsstreamrestore) {
        sndgs.aemsstreamrestore();
    }
    if (sndgs.eventrestore) {
        sndgs.eventrestore();
    }
    if (sndgs.streamrestore) {
        sndgs.streamrestore();
    }
    if (sndgs.midirestore) {
        sndgs.midirestore();
    }
    SNDI_freespkrtable();
    if (sndgs.bankremove) {
        sndgs.bankremove(-1);
    }
    SNDPLATFORM_restore(STARTMODE_FULL);
    SNDSYS_entercritical();
    SNDMEMI_free(sndgs.chan);
    SNDMEMI_free(sndgs.banklist);
    SNDSYS_leavecritical();
    int result = SNDMEMI_restore();
    sndgs.installed = 0;
    SNDI_mutexfree();
    return result;
}

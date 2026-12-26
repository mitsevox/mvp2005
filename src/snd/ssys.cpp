// The class interface to the sound system as a whole: its output mode, voices and memory.
#include "snd/cmn/sndcmn.h"
#include "snd/sndstream.h"
#include "snd/ssys.h"
#include "snd/cmn/snddrv.h"
#include "snd/satospkr.h"

#include <string.h>

// The heap that the game gave to the sound system.
void *gSoundHeap = 0;

// The output mode the sound system starts in.
Snd::OutputMode gOutputMode = Snd::OUTPUTMODE_PROLOGIC2;

// The volume that scales every voice.
float Snd::gMasterVol = 1.0f;

// How many effects a voice can be sent to.
int gFxBusCount = 1;

// The voice counts that wait for the running sound system, by device.
DeferredVoiceCount lbl_8069CB5C[4];

// Four more that Init marks as not waiting. Nothing else uses them.
DeferredVoiceCount lbl_8069CB7C[4];

DeferredOutputMode lbl_8069CB9C;

int lbl_8069CBA4;

// Reports whether the hardware can play a mode: mono and Pro Logic II always, stereo with two channels or more.
Snd::Result Snd::System::CapOutputMode(OutputMode mode, bool *psupported) {
    SNDSYSOPTS options;

    *psupported = false;
    SNDI_getopts(&options);
    switch (mode) {
    case OUTPUTMODE_STEREO:
        if (options.cap.outputchannelsmax > 1) {
            *psupported = true;
        }
        break;
    case OUTPUTMODE_MONO:
    case OUTPUTMODE_PROLOGIC2:
        *psupported = true;
        break;
    case OUTPUTMODE_4POINT0:
    case OUTPUTMODE_5POINT1:
    case OUTPUTMODE_DTS4POINT0:
    case OUTPUTMODE_DTS5POINT1:
        break;
    }
    return RESULT_OK;
}

// Saves the selected mode immediately or queues it for the active sound system.
Snd::Result Snd::System::SetOutputMode(OutputMode mode) {
    bool supported;
    CapOutputMode(mode, &supported);
    if (!supported) {
        return RESULT_ERR_INVOPT;
    }
    if (!sndgs.installed) {
        gOutputMode = mode;
    } else {
        lbl_8069CB9C.mode = mode;
        lbl_8069CB9C.pending = 1;
    }
    return RESULT_OK;
}

// Sets how many voices a device may use. While the sound system runs, the count waits for the next start.
Snd::Result Snd::System::SetVoices(Device device, int voices) {
    SNDSYSOPTS options;

    SNDI_getopts(&options);
    switch (device) {
    case DEVICE_MAIN:
        if (!sndgs.installed) {
            options.set.voicesmaincpu = voices;
        } else {
            lbl_8069CB5C[device].voices = voices;
            lbl_8069CB5C[device].pending = 1;
        }
        break;
    case DEVICE_HARDWARE:
        if (!sndgs.installed) {
            options.set.voicesdsp = voices;
        } else {
            lbl_8069CB5C[device].voices = voices;
            lbl_8069CB5C[device].pending = 1;
        }
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    if (!sndgs.installed) {
        SNDI_setopts(&options);
    }
    return RESULT_OK;
}

// The GameCube has no compatibility levels.
Snd::Result Snd::System::SetCompatibilityLevel(CompatibilityMode) {
    return RESULT_ERR_INVOPT;
}

// Starts the sound system with the chosen heap and output mode.
Snd::Result Snd::System::Init(const int headerversion) {
    SNDSYSOPTS options;

    Result result = SNDI_getopts(&options);
    if (result < 0) {
        // EA converts the error a second time here, so most errors come back as RESULT_ERR_GENERAL.
        return SNDI_converterror(result);
    }
    for (int i = 0; i < DEVICE_MAX; ++i) {
        lbl_8069CB5C[i].pending = 0;
        lbl_8069CB7C[i].pending = 0;
    }
    lbl_8069CB9C.pending = 0;
    sndgs.logmixing = 0;
    sndgs.logcallbackfn = 0;
    SNDPLATFORM_ModeSetUp(&options, gOutputMode);
    SNDI_setopts(&options);
    SNDSYSI_init(gSoundHeap, lbl_8069CBA4, headerversion);
    return RESULT_OK;
}

// Reports whether SND has completed initialization.
bool Snd::System::IsInited() {
    return sndgs.installed == 1;
}

// Restores the sound system and releases its reference to the caller's heap.
Snd::Result Snd::System::Restore() {
    SNDSYS_restore();
    gSoundHeap = 0;
    return RESULT_OK;
}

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

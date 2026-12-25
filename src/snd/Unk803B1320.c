// The effects and mode routines use the existing provisional split.
#include "snd/sndstream.h"
#include "snd/sndmixer.h"

// Whether the effects buffers are there.
int gEffectsReady = 0;

// The effects of each bus and the memory their buffers share.
MIXFXNODE **lbl_806AA2C0;
MIXFXBUFFERS lbl_806AA2C4;

// Sets the number of output channels for the supported GameCube sound modes.
Snd::Result SNDPLATFORM_ModeSetUp(SNDSYSOPTS *options, Snd::OutputMode mode) {
    switch (mode) {
    case Snd::OUTPUTMODE_MONO:
        options->set.outputchannels = 1;
        break;
    case Snd::OUTPUTMODE_STEREO:
        options->set.outputchannels = 2;
        break;
    case Snd::OUTPUTMODE_PROLOGIC2:
        options->set.outputchannels = 4;
        break;
    }
    return Snd::RESULT_OK;
}

// Releases the mixer effects lists and their shared gain allocation.
extern "C" void MIX_destroyFxglobals() {
    if (gEffectsReady) {
        SNDMEMI_free(lbl_806AA2C4.inputs);
        for (int i = 0; i < gFxBusCount; ++i) {
            MIXFXNODE *node = lbl_806AA2C0[i];
            if (node) {
                MIXFXNODE *entry = node;
                do {
                    MIXFXNODE *next = entry->next;
                    SNDMEMI_free(entry);
                    entry = next;
                } while (entry);
            }
        }
        SNDMEMI_free(lbl_806AA2C0);
        gEffectsReady = 0;
    }
}

#ifndef SND_SSYS_H
#define SND_SSYS_H

#include <snd/sndo.h>

// The running sound system consumes a pending mode separately from the startup default.
struct DeferredOutputMode {
    Snd::OutputMode mode;
    int pending;
};

namespace Snd {
extern void *pheap;
}
extern Snd::OutputMode gOutputMode;
extern char sndlibauthor[];

// A voice count set for a device while the sound system runs.
struct DeferredVoiceCount {
    unsigned char voices;
    int pending;
};

extern DeferredVoiceCount lbl_8069CB5C[4];
extern DeferredVoiceCount lbl_8069CB7C[4];
extern DeferredOutputMode lbl_8069CB9C;
extern int lbl_8069CBA4; // Size of the sound heap.

// Turns an error of the C interface into one of the class interface.
static inline Snd::Result SNDI_converterror(int error) {
    Snd::Result result;

    switch (error) {
    case SND_OK:
        result = Snd::RESULT_OK;
        break;
    case SNDERR_FILE_NOT_FOUND:
        result = Snd::RESULT_ERR_FILEERROR;
        break;
    case SNDERR_INUSE:
        result = Snd::RESULT_ERR_ALREADYINUSE;
        break;
    case SNDERR_UNSUPPORTED:
        result = Snd::RESULT_ERR_UNSUPPORTEDOPT;
        break;
    case SNDERR_NOT_INITED:
        result = Snd::RESULT_ERR_NOTINIT;
        break;
    case SNDERR_NO_DRIVER:
        result = Snd::RESULT_ERR_DRIVER;
        break;
    case SNDERR_MEM:
    case SNDERR_ALLOCATE:
        result = Snd::RESULT_ERR_MEMERROR;
        break;
    case SNDERR_INV_PARAM:
        result = Snd::RESULT_ERR_INVPARAM;
        break;
    case SNDERR_FORMAT:
        result = Snd::RESULT_ERR_INVDATAFORMAT;
        break;
    default:
        result = Snd::RESULT_ERR_GENERAL;
        break;
    }
    return result;
}

int SNDSYS_getopts(SNDSYSOPTS *opts);
int SNDSYS_setopts(SNDSYSOPTS *opts);
static inline Snd::Result SNDI_getopts(SNDSYSOPTS *opts) {
    return SNDI_converterror(SNDSYS_getopts(opts));
}

static inline Snd::Result SNDI_setopts(SNDSYSOPTS *opts) {
    return SNDI_converterror(SNDSYS_setopts(opts));
}

int SNDSYSI_init(void *heap, int heapSize, int headerVersion);
int SNDSYSI_chanpubinit();
int SNDSYS_restore();
int SNDPLATFORM_outputcaps();
int SNDPLATFORM_outputset();
Snd::Result SNDPLATFORM_ModeSetUp(SNDSYSOPTS *options, Snd::OutputMode mode);

#endif

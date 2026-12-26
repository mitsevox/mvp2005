// The comments of nfsmw's sndcmn.h name this file spat2hdr.c.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/satospkr.h"
#include "snd/cmn/sndtag.h"

#include <string.h>

// Reads what a bank says about one sample: its format, its settings and where its samples are. A patch made by
// a generator ("GSTR") goes to that parser instead.
void SNDI_patchtohdr(void *psampledata, TAGGEDPATCH *patch, SNDSAMPLEFORMAT *format, SNDSAMPLEATTR *attributes,
                     SNDSAMPLEDESC *description, unsigned char *pgenerated) {
    SNDTAGINFO tag;
    int userData = 0;
    int renderMode = SND_PLAYLOC_DSP;
    char **audioRamAddress = 0;
    unsigned char *id = (unsigned char *)patch;

    memset(format, 0, sizeof(*format));
    memset(attributes, 0, sizeof(*attributes));
    memset(description, 0, sizeof(*description));
    // The test for "PT", the mark of a normal patch, is not needed: such a patch cannot start with "GSTR".
    if (!(id[0] == 'P' && id[1] == 'T') && id[0] == 'G' && id[1] == 'S' && id[2] == 'T' && id[3] == 'R') {
        SNDI_patchtohdrgen(0, (Sndgendef::GENTAGGEDPATCH *)patch, format, attributes, description);
        if (pgenerated) {
            *pgenerated = 1;
        }
        return;
    }
    if (pgenerated) {
        *pgenerated = 0;
    }
    SND_attrsetdef(attributes);
    tag.cursor = (unsigned char *)patch + 4;
    format->samplerate = 24000;
    format->channels = 1;
    format->samplerep = SND_SR_SIGN16BIG_BLK;
    description->totalframes = 0;
    while (SNDI_gettag(&tag)) {
        if (tag.tag == SNDTAG_SAMPLEREP) {
            format->samplerep = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH0) {
            attributes->azimuth[0] = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH1) {
            attributes->azimuth[1] = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH2) {
            attributes->azimuth[2] = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH3) {
            attributes->azimuth[3] = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH4) {
            attributes->azimuth[4] = tag.value;
        } else if (tag.tag == SNDTAG_AZIMUTH5) {
            attributes->azimuth[5] = tag.value;
        } else if (tag.tag == SNDTAG_STRETCHDATA0) {
            attributes->ptsdata[0] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[0], tag.payload, tag.size);
            attributes->tsdatasize[0] = tag.size;
        } else if (tag.tag == SNDTAG_STRETCHDATA1) {
            attributes->ptsdata[1] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[1], tag.payload, tag.size);
            attributes->tsdatasize[1] = tag.size;
        } else if (tag.tag == SNDTAG_STRETCHDATA2) {
            attributes->ptsdata[2] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[2], tag.payload, tag.size);
            attributes->tsdatasize[2] = tag.size;
        } else if (tag.tag == SNDTAG_STRETCHDATA3) {
            attributes->ptsdata[3] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[3], tag.payload, tag.size);
            attributes->tsdatasize[3] = tag.size;
        } else if (tag.tag == SNDTAG_STRETCHDATA4) {
            attributes->ptsdata[4] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[4], tag.payload, tag.size);
            attributes->tsdatasize[4] = tag.size;
        } else if (tag.tag == SNDTAG_STRETCHDATA5) {
            attributes->ptsdata[5] = SNDMEMI_allocz(tag.size);
            Snd::Util::MemCpy(attributes->ptsdata[5], tag.payload, tag.size);
            attributes->tsdatasize[5] = tag.size;
        } else if (tag.tag == SNDTAG_PLATFORMVER) {
            attributes->platformver = tag.value;
        } else if (tag.tag == SNDTAG_CHANNELS) {
            format->channels = tag.value;
        } else if (tag.tag == SNDTAG_SAMPLERATE) {
            format->samplerate = tag.value;
        } else if (tag.tag == SNDTAG_TOTALFRAMES) {
            description->totalframes = tag.value;
        } else if (tag.tag == SNDTAG_ARAMADDR) {
            audioRamAddress = (char **)tag.payload;
        } else if (tag.tag == SNDTAG_FXLEVEL0) {
            attributes->fxlevel0 = tag.value;
        } else if (tag.tag == SNDTAG_BENDRANGE) {
            attributes->bendrange = tag.value;
        } else if (tag.tag == SNDTAG_PRIORITY) {
            attributes->priority = tag.value;
        } else if (tag.tag == SNDTAG_RENDERMODE) {
            renderMode = tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES0) {
            description->psamples[0] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES1) {
            description->psamples[1] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES2) {
            description->psamples[2] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES3) {
            description->psamples[3] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES4) {
            description->psamples[4] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_SAMPLES5) {
            description->psamples[5] = (void *)tag.value;
        } else if (tag.tag == SNDTAG_USERDATA) {
            attributes->puserdata[userData] = tag.payload;
            attributes->userdatasize[userData] = tag.size;
            ++userData;
        }
    }
    attributes->rendermode = renderMode;

    for (int i = format->channels - 1; i >= 0; --i) {
        if (Snd::gFoldDownTarget == Snd::FOLDDOWNTARGET_STEREO && format->channels == 2) {
            attributes->azimuth[i] = 0;
        }
        attributes->azimuth[i] = sndgs.srcchancfg3d[format->channels - 1][i] + attributes->azimuth[i];
        if ((attributes->rendermode & SND_PLAYLOC_MAINCPU) || attributes->rendermode == SND_PLAYLOC_DEFAULT) {
            description->psamples[i] = (char *)psampledata + (int)description->psamples[i];
        }
        if ((attributes->rendermode & SND_PLAYLOC_SOUNDRAM) && audioRamAddress) {
            if (i == 0) {
                description->psamples[i] = *audioRamAddress;
            } else {
                description->psamples[i] = *audioRamAddress + ((char *)description->psamples[i] - (char *)description->psamples[0]);
            }
        }
    }
}

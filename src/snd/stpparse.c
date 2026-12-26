// Reads the settings of a sound out of its patch.
#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndtag.h"

// The envelope of a sound that brings none: full volume for the longest time there is.
ENVELOPE gDefaultEnvelope = {0x7FFFFFFF, 127};

// Reads one sound of a patch: starts from the default settings, then takes each setting the patch's tags give.
// Returns 1 when another sound follows in the patch.
int SNDI_parsetimbre(void **ptimbre, SNDIPATCHHEADER *header) {
    int values[SNDTAG_COMMON_COUNT];
    unsigned char *payloads[SNDTAG_COMMON_COUNT];
    int platformValues[SNDTAG_PLATFORM_COUNT];
    unsigned char *platformPayloads[SNDTAG_PLATFORM_COUNT];
    int azimuths[6] = { 0 };
    SNDTAGINFO tag;
    int more;
    int i;

    tag.cursor = (unsigned char *)*ptimbre;
    header->ptimbre = *ptimbre;
    for (i = 0; i < SNDTAG_COMMON_COUNT; ++i) {
        payloads[i] = 0;
    }
    for (i = 0; i < SNDTAG_PLATFORM_COUNT; ++i) {
        platformPayloads[i] = 0;
    }
    for (i = 0; i < 6; ++i) {
        header->ptimestretchdata[i] = 0;
        header->timestretchsize[i] = 0;
    }
    for (i = 0; i < 6; ++i) {
        header->pcodebookdata[i] = 0;
        header->ploopstatedata[i] = 0;
    }

    values[SNDTAG_VELMIN] = 0;
    values[SNDTAG_VELMAX] = 127;
    values[SNDTAG_KEYMIN] = 0;
    values[SNDTAG_KEYMAX] = 127;
    values[SNDTAG_PRIORITY] = 0;
    values[SNDTAG_BASEKEY] = 60;
    values[SNDTAG_RELEASEENVELOPE] = -1;
    values[SNDTAG_NUMENVELOPES] = 1;
    values[SNDTAG_BENDRANGE] = 0;
    values[SNDTAG_PAN] = 64;
    values[SNDTAG_RANDPAN] = 0;
    values[SNDTAG_VOL] = 127;
    values[SNDTAG_RANDVOL] = 0;
    values[SNDTAG_DETUNE] = 0;
    values[SNDTAG_RANDDETUNE] = 0;
    values[SNDTAG_VOLTABLE] = 0;
    values[SNDTAG_FXLEVEL0] = 0;
    header->numuserdata = 0;
    values[SNDTAG_BENDTABLE] = 0;
    values[SNDTAG_ENVELOPE] = (int)&gDefaultEnvelope;
    values[SNDTAG_LOOPOFFSET0] = 0;
    values[SNDTAG_LOOPOFFSET1] = 0;
    values[SNDTAG_LOOPOFFSET2] = 0;
    values[SNDTAG_LOOPOFFSET3] = 0;
    values[SNDTAG_LOOPOFFSET4] = 0;
    values[SNDTAG_LOOPOFFSET5] = 0;
    values[SNDTAG_INITIALENVVOL] = 127;
    values[SNDTAG_VOLLFO] = 0;
    values[SNDTAG_VOLLFOLENGTH] = 0;
    values[SNDTAG_VOLLFORAND] = 0;
    values[SNDTAG_PITCHLFO] = 0;
    values[SNDTAG_PITCHLFOLENGTH] = 0;
    values[SNDTAG_PITCHLFODEPTH] = 0;
    values[SNDTAG_PITCHLFORAND] = 0;
    values[SNDTAG_MASTERRANDDETUNE] = 0;
    values[SNDTAG_PANMULT] = 1;
    platformValues[SNDTAG_PLATFORMVER - SNDTAG_PLATFORM_FIRST] = 2;
    platformValues[SNDTAG_CHANNELS - SNDTAG_PLATFORM_FIRST] = 1;
    platformValues[SNDTAG_SAMPLERATE - SNDTAG_PLATFORM_FIRST] = 24000;
    platformValues[SNDTAG_TOTALFRAMES - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SUSTAINSTART - SNDTAG_PLATFORM_FIRST] = -1;
    platformValues[SNDTAG_SUSTAINEND - SNDTAG_PLATFORM_FIRST] = -1;
    platformValues[SNDTAG_SAMPLES0 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH0 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLES1 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH1 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLES2 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH2 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLES3 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH3 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLES4 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH4 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLES5 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_AZIMUTH5 - SNDTAG_PLATFORM_FIRST] = 0;
    platformValues[SNDTAG_SAMPLEREP - SNDTAG_PLATFORM_FIRST] = SND_SR_SIGN16BIG_BLK;
    platformValues[SNDTAG_RENDERMODE - SNDTAG_PLATFORM_FIRST] = SND_PLAYLOC_DSP;

    more = 0;
    while (SNDI_gettag(&tag)) {
        if (tag.tag < SNDTAG_COMMON_COUNT) {
            values[tag.tag] = tag.value;
            payloads[tag.tag] = tag.payload;
            if (tag.tag == SNDTAG_USERDATA) {
                header->puserdata[header->numuserdata] = tag.payload;
                header->userdatasize[header->numuserdata] = tag.size;
                ++header->numuserdata;
            }
        } else if (tag.tag >= SNDTAG_PLATFORM_FIRST && tag.tag <= SNDTAG_PLATFORM_LAST) {
            platformValues[tag.tag - SNDTAG_PLATFORM_FIRST] = tag.value;
            platformPayloads[tag.tag - SNDTAG_PLATFORM_FIRST] = tag.payload;
            if (tag.tag == SNDTAG_STRETCHDATA0) {
                header->ptimestretchdata[0] = tag.payload;
                header->timestretchsize[0] = tag.size;
            } else if (tag.tag == SNDTAG_STRETCHDATA1) {
                header->ptimestretchdata[1] = tag.payload;
                header->timestretchsize[1] = tag.size;
            } else if (tag.tag == SNDTAG_STRETCHDATA2) {
                header->ptimestretchdata[2] = tag.payload;
                header->timestretchsize[2] = tag.size;
            } else if (tag.tag == SNDTAG_STRETCHDATA3) {
                header->ptimestretchdata[3] = tag.payload;
                header->timestretchsize[3] = tag.size;
            } else if (tag.tag == SNDTAG_STRETCHDATA4) {
                header->ptimestretchdata[4] = tag.payload;
                header->timestretchsize[4] = tag.size;
            } else if (tag.tag == SNDTAG_STRETCHDATA5) {
                header->ptimestretchdata[5] = tag.payload;
                header->timestretchsize[5] = tag.size;
            }
        } else if (tag.tag == SNDTAG_NEXTSOUND) {
            more = 1;
            break;
        }
    }

    header->velmin = values[SNDTAG_VELMIN];
    header->velmax = values[SNDTAG_VELMAX];
    header->keymin = values[SNDTAG_KEYMIN];
    header->keymax = values[SNDTAG_KEYMAX];
    header->priority = values[SNDTAG_PRIORITY];
    header->basekey = values[SNDTAG_BASEKEY];
    header->releaseenvelope = values[SNDTAG_RELEASEENVELOPE];
    header->numenvelopes = values[SNDTAG_NUMENVELOPES];
    header->bendrange = values[SNDTAG_BENDRANGE];
    header->pan = values[SNDTAG_PAN];
    header->randpan = values[SNDTAG_RANDPAN];
    header->vol = values[SNDTAG_VOL];
    header->randvol = values[SNDTAG_RANDVOL];
    header->detune = values[SNDTAG_DETUNE];
    header->randdetune = values[SNDTAG_RANDDETUNE];
    header->pvoltable = payloads[SNDTAG_VOLTABLE] + values[SNDTAG_VOLTABLE];
    header->fxlevel0 = values[SNDTAG_FXLEVEL0];
    header->pbendtable = payloads[SNDTAG_BENDTABLE] + values[SNDTAG_BENDTABLE];
    header->penvelope = payloads[SNDTAG_ENVELOPE] + values[SNDTAG_ENVELOPE];
    header->loopoffset[0] = values[SNDTAG_LOOPOFFSET0];
    header->loopoffset[1] = values[SNDTAG_LOOPOFFSET1];
    header->loopoffset[2] = values[SNDTAG_LOOPOFFSET2];
    header->loopoffset[3] = values[SNDTAG_LOOPOFFSET3];
    header->loopoffset[4] = values[SNDTAG_LOOPOFFSET4];
    header->loopoffset[5] = values[SNDTAG_LOOPOFFSET5];
    header->initialenvvol = values[SNDTAG_INITIALENVVOL];
    header->plfovol = payloads[SNDTAG_VOLLFO] + values[SNDTAG_VOLLFO];
    header->lfovollength = values[SNDTAG_VOLLFOLENGTH];
    header->lfovolrand = values[SNDTAG_VOLLFORAND];
    header->plfopitch = payloads[SNDTAG_PITCHLFO] + values[SNDTAG_PITCHLFO];
    header->lfopitchlength = values[SNDTAG_PITCHLFOLENGTH];
    header->lfopitchdepth = values[SNDTAG_PITCHLFODEPTH];
    header->lfopitchrand = values[SNDTAG_PITCHLFORAND];
    header->masterranddetune = values[SNDTAG_MASTERRANDDETUNE];
    header->panmult = values[SNDTAG_PANMULT];
    header->platformver = platformValues[SNDTAG_PLATFORMVER - SNDTAG_PLATFORM_FIRST];
    header->numchan = platformValues[SNDTAG_CHANNELS - SNDTAG_PLATFORM_FIRST];
    header->samplerep = platformValues[SNDTAG_SAMPLEREP - SNDTAG_PLATFORM_FIRST];
    header->samplerate = platformValues[SNDTAG_SAMPLERATE - SNDTAG_PLATFORM_FIRST];
    header->totalframes = platformValues[SNDTAG_TOTALFRAMES - SNDTAG_PLATFORM_FIRST];
    header->sustainstart = platformValues[SNDTAG_SUSTAINSTART - SNDTAG_PLATFORM_FIRST];
    header->sustainend = platformValues[SNDTAG_SUSTAINEND - SNDTAG_PLATFORM_FIRST];
    header->rendermode = platformValues[SNDTAG_RENDERMODE - SNDTAG_PLATFORM_FIRST];
    header->paudioramaddr = (int *)platformPayloads[SNDTAG_ARAMADDR - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[0] = platformValues[SNDTAG_SAMPLES0 - SNDTAG_PLATFORM_FIRST];
    azimuths[0] = platformValues[SNDTAG_AZIMUTH0 - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[1] = platformValues[SNDTAG_SAMPLES1 - SNDTAG_PLATFORM_FIRST];
    azimuths[1] = platformValues[SNDTAG_AZIMUTH1 - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[2] = platformValues[SNDTAG_SAMPLES2 - SNDTAG_PLATFORM_FIRST];
    azimuths[2] = platformValues[SNDTAG_AZIMUTH2 - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[3] = platformValues[SNDTAG_SAMPLES3 - SNDTAG_PLATFORM_FIRST];
    azimuths[3] = platformValues[SNDTAG_AZIMUTH3 - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[4] = platformValues[SNDTAG_SAMPLES4 - SNDTAG_PLATFORM_FIRST];
    azimuths[4] = platformValues[SNDTAG_AZIMUTH4 - SNDTAG_PLATFORM_FIRST];
    header->sampleoffset[5] = platformValues[SNDTAG_SAMPLES5 - SNDTAG_PLATFORM_FIRST];
    azimuths[5] = platformValues[SNDTAG_AZIMUTH5 - SNDTAG_PLATFORM_FIRST];
    header->pcodebookdata[0] = platformPayloads[SNDTAG_CODEBOOK0 - SNDTAG_PLATFORM_FIRST];
    header->pcodebookdata[1] = platformPayloads[SNDTAG_CODEBOOK1 - SNDTAG_PLATFORM_FIRST];
    header->ploopstatedata[0] = platformPayloads[SNDTAG_LOOPSTATE0 - SNDTAG_PLATFORM_FIRST];
    header->ploopstatedata[1] = platformPayloads[SNDTAG_LOOPSTATE1 - SNDTAG_PLATFORM_FIRST];
    if (header->numchan > 2) {
        header->pcodebookdata[2] = platformPayloads[SNDTAG_CODEBOOK2 - SNDTAG_PLATFORM_FIRST];
        header->ploopstatedata[2] = platformPayloads[SNDTAG_LOOPSTATE2 - SNDTAG_PLATFORM_FIRST];
    }
    if (header->numchan > 3) {
        header->pcodebookdata[3] = platformPayloads[SNDTAG_CODEBOOK3 - SNDTAG_PLATFORM_FIRST];
        header->ploopstatedata[3] = platformPayloads[SNDTAG_LOOPSTATE3 - SNDTAG_PLATFORM_FIRST];
    }
    if (header->numchan > 4) {
        header->pcodebookdata[4] = platformPayloads[SNDTAG_CODEBOOK4 - SNDTAG_PLATFORM_FIRST];
        header->ploopstatedata[4] = platformPayloads[SNDTAG_LOOPSTATE4 - SNDTAG_PLATFORM_FIRST];
    }
    if (header->numchan > 5) {
        header->pcodebookdata[5] = platformPayloads[SNDTAG_CODEBOOK5 - SNDTAG_PLATFORM_FIRST];
        header->ploopstatedata[5] = platformPayloads[SNDTAG_LOOPSTATE5 - SNDTAG_PLATFORM_FIRST];
    }

    for (i = 0; i < header->numchan; ++i) {
        if (Snd::gFoldDownTarget == Snd::FOLDDOWNTARGET_STEREO && header->numchan == 2) {
            azimuths[i] = 0;
        }
        header->azimuth[i] = sndgs.srcchancfg3d[header->numchan - 1][i] + azimuths[i];
    }
    *ptimbre = tag.cursor;
    return more;
}

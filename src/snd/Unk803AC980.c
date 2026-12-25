#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndtag.h"

extern unsigned char lbl_80625454;
extern ENVELOPE lbl_80625458; // The envelope of a sound that has none: full volume without an end.

// Returns a nonzero patch key that is free on all active voices.
int SNDBANKI_findfreekey() {
    if (++lbl_80625454 == 0) {
        ++lbl_80625454;
    }
    for (int i = 0; i < sndgs.voicestotal; ++i) {
        CHANPUB *voice = &sndgs.chan[i];
        if (voice->status && voice->patchkey == lbl_80625454) {
            return SNDBANKI_findfreekey();
        }
    }
    return lbl_80625454;
}

// Plays one sound of a patch: takes voices for its channels and sets them up from the patch, the options and the
// random spread the patch asks for. Tries the next way of playing when the driver refuses one.
int SNDBANKI_playtimbre(int bhandle, int patnum, void *psampledata, SNDPLAYOPTS *pspo, SNDIPATCHHEADER *pph, int key, int velocity, int detune) {
    int minVoice;
    int maxVoice;
    int handle = SNDERR_ALLOCATE;
    int done = 0;
    int renderIndex = 0;
    int bend = pspo->bend;
    int fxLevel = pspo->fxlevel0;
    int renderMode;
    int i;

    // Nothing ever sets done.
    while (!done && (renderMode = SNDI_validrendermode(&renderIndex, pph)) != 0) {
        SNDPLATFORM_getvoicerange(renderMode, &minVoice, &maxVoice);
        int voice = SNDVOICEI_alloc(pph->numchan, pph->priority, &handle, minVoice, maxVoice);
        if (voice < 0) {
            continue;
        }
        CHANPUB *master = &sndgs.chan[voice];

        int pan = pph->pan;
        if (pph->randpan) {
            pan += randrange(pph->randpan);
            if (pan < 0) {
                pan = 0;
            } else if (pan > 127) {
                pan = 127;
            }
        }
        master->builtinazimuth = SNDI_pantoazimuth(pan);

        master->initialdetune = pph->detune;
        master->initialdetune -= (pph->basekey - key) * 100;
        if (detune) {
            master->initialdetune += detune;
        }
        if (pph->randdetune) {
            master->initialdetune += randrange(pph->randdetune);
        }
        master->pbendtable = (SCALINGTABLE *)pph->pbendtable;

        int vol = pph->vol;
        if (pph->randvol) {
            vol += randrange(pph->randvol);
        }
        if (vol > 127) {
            vol = 127;
        }
        if (vol < 0) {
            vol = 0;
        }
        master->bendrange = pph->bendrange * 100;
        master->pitchbend = bend;
        vol = vol * velocity / 127;

        master->paenvelope = (ENVELOPE *)pph->penvelope;
        master->envvol = pph->initialenvvol << 16;
        master->envduration = master->paenvelope->duration;
        if (master->envduration < 0) {
            master->envduration = 0x7FFFFFFF;
        }
        master->envpertick = ((master->paenvelope->targetvol << 16) - master->envvol) / master->envduration;

        master->ppitchlfo = (SCALINGTABLE *)pph->plfopitch;
        master->pitchlfolength = pph->lfopitchlength;
        master->pitchlfodepth = pph->lfopitchdepth;
        if (pph->lfovolrand) {
            master->curvollfoentry = iSNDrandom() % pph->lfovolrand;
        } else {
            master->curvollfoentry = 0;
        }
        if (pph->lfopitchrand) {
            master->curpitchlfoentry = iSNDrandom() % pph->lfopitchlength;
        } else {
            master->curpitchlfoentry = 0;
        }

        master->timemult = pspo->timemult;
        master->progpitch = pspo->pitchmult;
        master->detunepitch = 0;
        iSNDcalcpitch(voice);
        master->bhandle = bhandle;
        master->patnum = patnum;
        master->sustainend = pph->sustainend;
        master->frames = pph->totalframes;
        master->samplerate = pph->samplerate;
        master->samplerep = pph->samplerep;
        master->numchan = pph->numchan;

        float programmedVol = pspo->vol * (1.0f / 127.0f);
        for (i = 0; i < pph->numchan; ++i) {
            master->azimuthOffsets[i] = pph->azimuth[i] - sndgs.srcchancfg3d[pph->numchan - 1][i];
            int channelVoice = master->voices[i];
            CHANPUB *channel = &sndgs.chan[channelVoice];
            channel->rendermode = renderMode;
            channel->builtinvol = vol;
            channel->drylevel = pspo->drylevel;
            channel->programmedVol = programmedVol;
            channel->pvoltable = (SCALINGTABLE *)pph->pvoltable;
            channel->fadePer100Hz = 0.0f;
            channel->numenvelopes = pph->numenvelopes;
            channel->releaseenvelope = pph->releaseenvelope;
            channel->curenvelope = 0;
            channel->envvol = master->envvol;
            channel->envduration = master->envduration;
            channel->envpertick = master->envpertick;
            channel->paenvelope = master->paenvelope;
            channel->vollfolength = pph->lfovollength;
            channel->curvollfoentry = master->curvollfoentry;
            channel->pvollfo = (SCALINGTABLE *)pph->plfovol;
            iSNDcalcvol(channelVoice);
            if (i == Snd::CHANNEL_LFE) {
                channel->isLfe = 1;
            } else {
                channel->isLfe = 0;
            }
        }
        if (pph->numchan == 1) {
            master->azimuth = master->builtinazimuth + pspo->azimuth;
            master->azimuth += master->azimuthOffsets[0];
            master->elevation = pspo->elevation;
        } else {
            const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][pph->numchan - 1];
            for (i = 0; i < pph->numchan; ++i) {
                CHANPUB *channel = &sndgs.chan[master->voices[i]];
                channel->azimuth = azimuths[i] << 8;
                channel->azimuth += master->azimuthOffsets[i];
                channel->elevation = 0;
            }
        }
        master->progfxlevel = fxLevel;
        for (i = 0; i < lbl_80625448; ++i) {
            master->pFxVolume[i].fxLevel = fxLevel * (1.0f / 127.0f);
        }
        if (SNDPLATFORM_playtimbre(pph, psampledata, voice, pspo->timemult, pspo->lowpasscutoff, pspo->highpasscutoff) < 0) {
            for (i = 0; i < pph->numchan; ++i) {
                SNDVOICEI_free(sndgs.chan[voice].voices[i]);
            }
            handle = SNDERR_ALLOCATE;
        } else {
            break;
        }
    }
    return handle;
}

// Plays every sound of a patch that the key and the velocity call for, and ties them together with one key.
int SNDBANKI_playpatch(void *psampledata, TAGGEDPATCH *ptp, int bhandle, int patnum, SNDPLAYOPTS *pspo) {
    SNDIPATCHHEADER header;
    int handles[12];
    CHANPUB *voice = 0;
    int sounds = 0;
    int detuned = 0;
    int detune = 0;
    int result = SNDERR_ALLOCATE;
    int more;
    int index;
    int i;

    if (!ptp) {
        return SNDERR_INV_PARAM;
    }
    if (!psampledata) {
        psampledata = ptp;
    }
    int key = pspo->keynum;
    int velocity = pspo->velocity;
    ptp = (TAGGEDPATCH *)((char *)ptp + 4);
    int patchKey = SNDBANKI_findfreekey();
    do {
        more = SNDI_parsetimbre((void **)&ptp, &header);
        if (!detuned) {
            if (header.masterranddetune) {
                detune = randrange(header.masterranddetune);
            }
            detuned = 1;
        }
        if (velocity >= header.velmin && velocity <= header.velmax && key >= header.keymin && key <= header.keymax) {
            result = SNDBANKI_playtimbre(bhandle, patnum, psampledata, pspo, &header, key, velocity, detune);
            if (result < 0) {
                goto stop;
            }
            handles[sounds++] = result;
            SNDBANKI_userdatacallback(&header, 1);
        }
    } while (more);

    // A later sound may have taken the voices of an earlier one.
    {
        int started = sounds;
        sounds = 0;
        for (i = 0; i < started; ++i) {
            if (!SNDover(handles[i])) {
                handles[sounds++] = handles[i];
            }
        }
    }
    if (sounds != 0) {
        if (sounds == 1) {
            index = SNDVOICEI_get(handles[0]);
            if (index >= 0) {
                voice = &sndgs.chan[index];
                voice->patchkey = 0;
                voice->ismaster = 0;
            }
        } else {
            for (i = 0; i < sounds; ++i) {
                index = SNDVOICEI_get(handles[i]);
                if (index >= 0) {
                    voice = &sndgs.chan[index];
                    voice->patchkey = patchKey;
                    voice->ismaster = 0;
                }
            }
            voice->ismaster = 1;
        }
        return result;
    }
stop:
    for (i = 0; i < sounds; ++i) {
        SNDstop(handles[i]);
    }
    return result;
}

// Applies the bounded time scale to every voice started by this handle.
int SNDCTRL_timemult(int shandle, int timemult) {
    if (timemult > 0x2000) {
        timemult = 0x2000;
    } else if (timemult < 0x800) {
        timemult = 0x800;
    }
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            sndgs.chan[channel].timemult = timemult;
            SNDPLATFORM_timemult(channel, timemult);
        }
    }
    return 0;
}

// Reads one sound of a patch: starts from the default settings, then takes each setting the patch's tags give.
// Returns 1 when another sound follows in the patch.
int SNDI_parsetimbre(void **ptimbre, SNDIPATCHHEADER *header) {
    int values[43];
    unsigned char *payloads[43];
    int platformValues[46];
    unsigned char *platformPayloads[46];
    int azimuths[6] = { 0 };
    SNDTAGINFO tag;
    int more;
    int i;

    tag.cursor = (unsigned char *)*ptimbre;
    header->ptimbre = *ptimbre;
    for (i = 0; i < 43; ++i) {
        payloads[i] = 0;
    }
    for (i = 0; i < 46; ++i) {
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

    values[0x01] = 0;
    values[0x02] = 127;
    values[0x03] = 0;
    values[0x04] = 127;
    values[0x06] = 0;
    values[0x07] = 60;
    values[0x08] = -1;
    values[0x09] = 1;
    values[0x0A] = 0;
    values[0x0C] = 64;
    values[0x0D] = 0;
    values[0x0E] = 127;
    values[0x0F] = 0;
    values[0x10] = 0;
    values[0x11] = 0;
    values[0x12] = 0;
    values[0x13] = 0;
    header->numuserdata = 0;
    values[0x17] = 0;
    values[0x19] = (int)&lbl_80625458;
    values[0x1A] = 0;
    values[0x26] = 0;
    values[0x27] = 0;
    values[0x28] = 0;
    values[0x29] = 0;
    values[0x2A] = 0;
    values[0x1C] = 127;
    values[0x1D] = 0;
    values[0x1E] = 0;
    values[0x1F] = 0;
    values[0x20] = 0;
    values[0x21] = 0;
    values[0x22] = 0;
    values[0x23] = 0;
    values[0x24] = 0;
    values[0x25] = 1;
    platformValues[0x80 - 0x80] = 2;
    platformValues[0x82 - 0x80] = 1;
    platformValues[0x84 - 0x80] = 24000;
    platformValues[0x85 - 0x80] = 0;
    platformValues[0x86 - 0x80] = -1;
    platformValues[0x87 - 0x80] = -1;
    platformValues[0x88 - 0x80] = 0;
    platformValues[0x9C - 0x80] = 0;
    platformValues[0x89 - 0x80] = 0;
    platformValues[0x9D - 0x80] = 0;
    platformValues[0x94 - 0x80] = 0;
    platformValues[0x9E - 0x80] = 0;
    platformValues[0x95 - 0x80] = 0;
    platformValues[0x9F - 0x80] = 0;
    platformValues[0xA2 - 0x80] = 0;
    platformValues[0xA6 - 0x80] = 0;
    platformValues[0xA3 - 0x80] = 0;
    platformValues[0xA7 - 0x80] = 0;
    platformValues[0xA0 - 0x80] = 7;
    platformValues[0x8C - 0x80] = SND_PLAYLOC_DSP;

    more = 0;
    while (SNDI_gettag(&tag)) {
        if (tag.tag <= 0x2A) {
            values[tag.tag] = tag.value;
            payloads[tag.tag] = tag.payload;
            if (tag.tag == 0x14) {
                header->puserdata[header->numuserdata] = tag.payload;
                header->userdatasize[header->numuserdata] = tag.size;
                ++header->numuserdata;
            }
        } else if (tag.tag >= 0x80 && tag.tag <= 0xAD) {
            platformValues[tag.tag - 0x80] = tag.value;
            platformPayloads[tag.tag - 0x80] = tag.payload;
            if (tag.tag == 0x98) {
                header->ptimestretchdata[0] = tag.payload;
                header->timestretchsize[0] = tag.size;
            } else if (tag.tag == 0x99) {
                header->ptimestretchdata[1] = tag.payload;
                header->timestretchsize[1] = tag.size;
            } else if (tag.tag == 0x9A) {
                header->ptimestretchdata[2] = tag.payload;
                header->timestretchsize[2] = tag.size;
            } else if (tag.tag == 0x9B) {
                header->ptimestretchdata[3] = tag.payload;
                header->timestretchsize[3] = tag.size;
            } else if (tag.tag == 0xA4) {
                header->ptimestretchdata[4] = tag.payload;
                header->timestretchsize[4] = tag.size;
            } else if (tag.tag == 0xA5) {
                header->ptimestretchdata[5] = tag.payload;
                header->timestretchsize[5] = tag.size;
            }
        } else if (tag.tag == 0xFE) {
            more = 1;
            break;
        }
    }

    header->velmin = values[0x01];
    header->velmax = values[0x02];
    header->keymin = values[0x03];
    header->keymax = values[0x04];
    header->priority = values[0x06];
    header->basekey = values[0x07];
    header->releaseenvelope = values[0x08];
    header->numenvelopes = values[0x09];
    header->bendrange = values[0x0A];
    header->pan = values[0x0C];
    header->randpan = values[0x0D];
    header->vol = values[0x0E];
    header->randvol = values[0x0F];
    header->detune = values[0x10];
    header->randdetune = values[0x11];
    header->pvoltable = payloads[0x12] + values[0x12];
    header->fxlevel0 = values[0x13];
    header->pbendtable = payloads[0x17] + values[0x17];
    header->penvelope = payloads[0x19] + values[0x19];
    header->loopoffset[0] = values[0x1A];
    header->loopoffset[1] = values[0x26];
    header->loopoffset[2] = values[0x27];
    header->loopoffset[3] = values[0x28];
    header->loopoffset[4] = values[0x29];
    header->loopoffset[5] = values[0x2A];
    header->initialenvvol = values[0x1C];
    header->plfovol = payloads[0x1D] + values[0x1D];
    header->lfovollength = values[0x1E];
    header->lfovolrand = values[0x1F];
    header->plfopitch = payloads[0x20] + values[0x20];
    header->lfopitchlength = values[0x21];
    header->lfopitchdepth = values[0x22];
    header->lfopitchrand = values[0x23];
    header->masterranddetune = values[0x24];
    header->panmult = values[0x25];
    header->platformver = platformValues[0x80 - 0x80];
    header->numchan = platformValues[0x82 - 0x80];
    header->samplerep = platformValues[0xA0 - 0x80];
    header->samplerate = platformValues[0x84 - 0x80];
    header->totalframes = platformValues[0x85 - 0x80];
    header->sustainstart = platformValues[0x86 - 0x80];
    header->sustainend = platformValues[0x87 - 0x80];
    header->rendermode = platformValues[0x8C - 0x80];
    header->paudioramaddr = (int *)platformPayloads[0x8A - 0x80];
    header->sampleoffset[0] = platformValues[0x88 - 0x80];
    azimuths[0] = platformValues[0x9C - 0x80];
    header->sampleoffset[1] = platformValues[0x89 - 0x80];
    azimuths[1] = platformValues[0x9D - 0x80];
    header->sampleoffset[2] = platformValues[0x94 - 0x80];
    azimuths[2] = platformValues[0x9E - 0x80];
    header->sampleoffset[3] = platformValues[0x95 - 0x80];
    azimuths[3] = platformValues[0x9F - 0x80];
    header->sampleoffset[4] = platformValues[0xA2 - 0x80];
    azimuths[4] = platformValues[0xA6 - 0x80];
    header->sampleoffset[5] = platformValues[0xA3 - 0x80];
    azimuths[5] = platformValues[0xA7 - 0x80];
    header->pcodebookdata[0] = platformPayloads[0x8F - 0x80];
    header->pcodebookdata[1] = platformPayloads[0x90 - 0x80];
    header->ploopstatedata[0] = platformPayloads[0x8D - 0x80];
    header->ploopstatedata[1] = platformPayloads[0x8E - 0x80];
    if (header->numchan > 2) {
        header->pcodebookdata[2] = platformPayloads[0x91 - 0x80];
        header->ploopstatedata[2] = platformPayloads[0x8B - 0x80];
    }
    if (header->numchan > 3) {
        header->pcodebookdata[3] = platformPayloads[0xAB - 0x80];
        header->ploopstatedata[3] = platformPayloads[0xA8 - 0x80];
    }
    if (header->numchan > 4) {
        header->pcodebookdata[4] = platformPayloads[0xAC - 0x80];
        header->ploopstatedata[4] = platformPayloads[0xA9 - 0x80];
    }
    if (header->numchan > 5) {
        header->pcodebookdata[5] = platformPayloads[0xAD - 0x80];
        header->ploopstatedata[5] = platformPayloads[0xAA - 0x80];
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

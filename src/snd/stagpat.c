// Starts the sounds of a patch.
#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndtag.h"

// The last key that was given to a patch.
unsigned char gLastPatchKey = 0;

// Returns a nonzero patch key that is free on all active voices.
int SNDBANKI_findfreekey() {
    if (++gLastPatchKey == 0) {
        ++gLastPatchKey;
    }
    for (int i = 0; i < sndgs.voicestotal; ++i) {
        CHANPUB *voice = &sndgs.chan[i];
        if (voice->status && voice->patchkey == gLastPatchKey) {
            return SNDBANKI_findfreekey();
        }
    }
    return gLastPatchKey;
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
        // EA's two lines differ: the volume wobble starts anywhere below its random spread, the pitch wobble anywhere
        // in its table.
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
        for (i = 0; i < gFxBusCount; ++i) {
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
    int started;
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
    started = sounds;
    sounds = 0;
    for (i = 0; i < started; ++i) {
        if (!SNDover(handles[i])) {
            handles[sounds++] = handles[i];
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

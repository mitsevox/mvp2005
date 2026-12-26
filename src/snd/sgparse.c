// The FIFA 2005 and UEFA maps place the generated patch parser in sgparse.o.
// The adjacent retail entry at 0x803B7FA8 has unresolved ownership.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/sndtag.h"

#include <string.h>

// Applies defaults and reads tagged overrides for a generated sample.
void SNDI_patchtohdrgen(void *, Sndgendef::GENTAGGEDPATCH *patch, SNDSAMPLEFORMAT *format,
                       SNDSAMPLEATTR *attributes, SNDSAMPLEDESC *description) {
    int values[SNDTAG_COMMON_COUNT];
    unsigned char *payloads[SNDTAG_COMMON_COUNT];
    int generatedValues[SNDTAG_PLATFORM_COUNT];
    unsigned char *generatedPayloads[SNDTAG_PLATFORM_COUNT];
    SNDTAGINFO tag;
    int userData = 0;

    memset(format, 0, sizeof(*format));
    memset(attributes, 0, sizeof(*attributes));
    memset(description, 0, sizeof(*description));
    SND_attrsetdef(attributes);
    tag.cursor = (unsigned char *)patch + 8;

    int i;
    for (i = 0; i < SNDTAG_COMMON_COUNT; ++i) {
        payloads[i] = 0;
    }
    for (i = 0; i < SNDTAG_PLATFORM_COUNT; ++i) {
        generatedPayloads[i] = 0;
    }
    generatedValues[SNDTAG_CHANNELS - SNDTAG_PLATFORM_FIRST] = 1;
    generatedValues[SNDTAG_SAMPLERATE - SNDTAG_PLATFORM_FIRST] = 48000;
    generatedValues[SNDTAG_TOTALFRAMES - SNDTAG_PLATFORM_FIRST] = 0;
    generatedValues[SNDTAG_SAMPLEREP - SNDTAG_PLATFORM_FIRST] = SND_SR_EAXA_BLK;

    while (SNDI_gettag(&tag)) {
        if (tag.tag < SNDTAG_COMMON_COUNT) {
            values[tag.tag] = tag.value;
            payloads[tag.tag] = tag.payload;
            if (tag.tag == SNDTAG_USERDATA) {
                attributes->puserdata[userData] = tag.payload;
                attributes->userdatasize[userData] = tag.size;
                ++userData;
            }
        } else {
            if (tag.tag < SNDTAG_PLATFORM_FIRST || tag.tag > SNDTAG_PLATFORM_LAST) {
                if (tag.tag != SNDTAG_NEXTSOUND) {
                    continue;
                }
                break;
            } else {
                generatedValues[tag.tag - SNDTAG_PLATFORM_FIRST] = tag.value;
                generatedPayloads[tag.tag - SNDTAG_PLATFORM_FIRST] = tag.payload;
            }
        }
    }

    format->channels = generatedValues[SNDTAG_CHANNELS - SNDTAG_PLATFORM_FIRST];
    format->samplerep = generatedValues[SNDTAG_SAMPLEREP - SNDTAG_PLATFORM_FIRST];
    format->samplerate = generatedValues[SNDTAG_SAMPLERATE - SNDTAG_PLATFORM_FIRST];
    description->totalframes = generatedValues[SNDTAG_TOTALFRAMES - SNDTAG_PLATFORM_FIRST];
    attributes->rendermode = SND_PLAYLOC_MAINCPU;
    attributes->platformver = 3;
    for (i = 0; i < format->channels; ++i) {
        attributes->azimuth[i] = sndgs.srcchancfg3d[format->channels - 1][i];
    }
}

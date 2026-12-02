// The FIFA 2005 and UEFA maps place the generated patch parser in sgparse.o.
// The adjacent retail entry at 0x803B7FA8 has unresolved ownership.
#include "snd/cmn/sndtag.h"
#include "snd/sndo.h"

#include <string.h>

namespace Sndgendef {
struct GENTAGGEDPATCH;
}

extern unsigned short lbl_8069CA54[6][6];

// Applies defaults and reads tagged overrides for a generated sample.
void SNDI_patchtohdrgen(void *, Sndgendef::GENTAGGEDPATCH *patch, SNDSAMPLEFORMAT *format,
                       SNDSAMPLEATTR *attributes, SNDSAMPLEDESC *description) {
    int values[43];
    unsigned char *payloads[43];
    int generatedValues[46];
    unsigned char *generatedPayloads[46];
    SNDTAGINFO tag;
    int userData = 0;

    memset(format, 0, sizeof(*format));
    memset(attributes, 0, sizeof(*attributes));
    memset(description, 0, sizeof(*description));
    SND_attrsetdef(attributes);
    tag.cursor = (unsigned char *)patch + 8;

    int i;
    for (i = 0; i < 43; ++i) {
        payloads[i] = 0;
    }
    for (i = 0; i < 46; ++i) {
        generatedPayloads[i] = 0;
    }
    generatedValues[0x82 - 0x80] = 1;
    generatedValues[0x84 - 0x80] = 48000;
    generatedValues[0x85 - 0x80] = 0;
    generatedValues[0xA0 - 0x80] = 10;

    while (SNDI_gettag(&tag)) {
        if (tag.tag <= 0x2A) {
            values[tag.tag] = tag.value;
            payloads[tag.tag] = tag.payload;
            if (tag.tag == 0x14) {
                attributes->puserdata[userData] = tag.payload;
                attributes->userdatasize[userData] = tag.size;
                ++userData;
            }
        } else {
            if (tag.tag < 0x80 || tag.tag > 0xAD) {
                if (tag.tag != 0xFE) {
                    continue;
                }
                break;
            } else {
                generatedValues[tag.tag - 0x80] = tag.value;
                generatedPayloads[tag.tag - 0x80] = tag.payload;
            }
        }
    }

    format->channels = generatedValues[0x82 - 0x80];
    format->samplerep = generatedValues[0xA0 - 0x80];
    format->samplerate = generatedValues[0x84 - 0x80];
    description->totalframes = generatedValues[0x85 - 0x80];
    attributes->rendermode = SND_PLAYLOC_MAINCPU;
    attributes->platformver = 3;
    for (i = 0; i < format->channels; ++i) {
        attributes->azimuth[i] = lbl_8069CA54[format->channels - 1][i];
    }
}

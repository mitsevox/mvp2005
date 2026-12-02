// Both SN maps place the packetized EA XA unpacker in supxapf.o.
#include "snd/cmn/sndunpack.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include <string.h>

// Decodes queued XA packets and uses each packet's seed samples when its format supplies them.
int SFILTER_unpackxapf(void *state, int count, void *, void *output, int) {
    XAUNPACKPFSTATE *unpack = (XAUNPACKPFSTATE *)state;
    float *dest = (float *)output;
    int total = 0;
    int useSeed = 0;
    if (unpack->framesUsed) {
        SNDPKTPLAYI_freeframes(unpack->packet, unpack->channel, unpack->framesUsed);
        unpack->framesUsed = 0;
    }
    if (count > 0) {
        do {
            int decoded = unpack->decoder->Decode(&dest, count);
            unpack->frame += decoded;
            dest += decoded;
            unpack->framesUsed += decoded;
            total += decoded;
            if (decoded < count) {
                count -= decoded;
                int continuation;
                unpack->samples = (unsigned char *)SNDPKTPLAYI_get(unpack->packet, unpack->channel,
                                                                  &unpack->frames, &continuation);
                if (unpack->samples) {
                    if (unpack->format <= 2) {
                        useSeed = 1;
                    }
                    if (useSeed) {
                        Snd::XAFSTATE initial;
                        const short *seed = (const short *)unpack->samples;
                        initial.history[0] = seed[0];
                        initial.history[1] = seed[1];
                        unpack->decoder->SetState(&initial);
                        unpack->samples += 2 * sizeof(*seed);
                    }
                    unpack->frame = 0;
                    unpack->decoder->Feed(unpack->samples, unpack->frames * 4, unpack->frames);
                } else {
                    if (count > 0 && unpack->framesUsed) {
                        memset(dest, 0, count * sizeof(*dest));
                    }
                    count = 0;
                }
            } else {
                count -= decoded;
            }
        } while (count > 0);
    }
    return total;
}

// Releases the decoder held by the EA XA packet stream.
void SFILTER_unpackxapfrestore(void *state) {
    XAUNPACKPFSTATE *unpack = (XAUNPACKPFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CEAXABLKDecf::operator delete(unpack->decoder);
    }
}

// Starts a packetized XA source before the first packet arrives.
void SFILTER_unpackxapfinit(void *state, UNPACKINITPARAMS *params) {
    XAUNPACKPFSTATE *unpack = (XAUNPACKPFSTATE *)state;
    unpack->link.filter = SFILTER_unpackxapf;
    unpack->link.restore = SFILTER_unpackxapfrestore;
    unpack->packet = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    unpack->channel = SNDDRV_getsamplechan(params->voice);
    unpack->format = params->format;
    unpack->samples = 0;
    unpack->frames = params->frames;
    unpack->frame = 0;
    unpack->framesUsed = 0;
    unpack->decoder = new Snd::CEAXABLKDecf;
}

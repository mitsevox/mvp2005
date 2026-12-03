// Both SN maps place the packetized PCM unpacker in suppf.o.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndunpack.h"
#include <string.h>

// Releases previously consumed frames and converts newly available packet samples for the mixer.
int SFILTER_unpackpf(void *state, int count, void *, void *output, int) {
    PCMUNPACKPFSTATE *unpack = (PCMUNPACKPFSTATE *)state;
    float *dest = (float *)output;
    if (unpack->framesUsed) {
        SNDPKTPLAYI_freeframes(unpack->packet, unpack->channel, unpack->framesUsed);
        unpack->framesUsed = 0;
    }

    if (count <= 0) {
        return unpack->framesUsed;
    }
    do {
        if (unpack->frame >= unpack->frames) {
            int frames;
            int continuation;
            unpack->samples = (const short *)SNDPKTPLAYI_get(unpack->packet, unpack->channel, &frames, &continuation);
            if (!unpack->samples) {
                if (unpack->framesUsed) {
                    memset(dest, 0, count * sizeof(*dest));
                }
                break;
            }
            unpack->frame = 0;
            unpack->frames = frames;
        }

        int frames = unpack->frames - unpack->frame;
        if (count < frames) {
            frames = count;
        }
        if (unpack->unpack) {
            const unsigned char *samples = (const unsigned char *)unpack->samples;
            lbl_806AA2D4.decode16(frames, (const short *)(samples + ((unsigned int)unpack->frame << 1)), dest);
        }
        dest += frames;
        unpack->frame += frames;
        count -= frames;
        unpack->framesUsed += frames;
    } while (count > 0);
    return unpack->framesUsed;
}

// Starts before the first packet and binds the state to the source voice's packet channel.
void SFILTER_unpackpfinit(void *state, UNPACKINITPARAMS *params) {
    PCMUNPACKPFSTATE *unpack = (PCMUNPACKPFSTATE *)state;
    unpack->link.filter = SFILTER_unpackpf;
    unpack->packet = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    unpack->channel = SNDDRV_getsamplechan(params->voice);
    unpack->frames = -1;
    unpack->samples = 0;
    unpack->frame = 0;
    unpack->unpack = params->unpack;
    unpack->framesUsed = 0;
}

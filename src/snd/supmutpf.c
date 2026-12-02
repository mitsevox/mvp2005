// Both SN maps place the packetized MT unpacker in supmutpf.o.
#include "snd/cmn/sndunpack.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include <string.h>

// Refills the MT decoder from the packet queue and preserves continuation state across packets.
int SFILTER_unpackmtpf(void *state, int count, void *, void *output, int) {
    MTUNPACKPFSTATE *unpack = (MTUNPACKPFSTATE *)state;
    float *dest = (float *)output;
    int total = 0;
    if (unpack->framesUsed) {
        SNDPKTPLAYI_freeframes(unpack->packet, unpack->channel, unpack->framesUsed);
        unpack->framesUsed = 0;
    }
    if (count > 0) {
        do {
            int decoded = unpack->decoder->Decode(&dest, count);
            unpack->packetFrame += decoded;
            dest += decoded;
            unpack->framesUsed += decoded;
            total += decoded;
            if (decoded < count) {
                count -= decoded;
                int continuation;
                unpack->samples = (unsigned char *)SNDPKTPLAYI_get(unpack->packet, unpack->channel,
                                                                  &unpack->frames, &continuation);
                if (unpack->samples) {
                    unpack->packetFrame = 0;
                    Snd::MTFSTATE initial;
                    if (unpack->format <= 2) {
                        if (!continuation) {
                            initial = unpack->decoder->GetState();
                            initial.resetHeader = 1;
                            unpack->decoder->SetState(&initial, 0);
                        } else {
                            initial = unpack->decoder->GetState();
                            initial.resetHeader = 0;
                            unpack->decoder->SetState(&initial, 0);
                        }
                        unpack->decoder->SetCodecVersion(0);
                    } else {
                        if (!continuation) {
                            initial = unpack->decoder->GetState();
                            initial.bufferedFrames = 0;
                            initial.resetHeader = 1;
                        } else {
                            initial = unpack->decoder->GetState();
                            initial.resetHeader = 0;
                        }
                        unpack->decoder->SetState(&initial, 0);
                        unpack->decoder->SetCodecVersion(1);
                    }
                    unpack->decoder->Feed(unpack->samples + 1, unpack->frames * 4, unpack->frames);
                } else {
                    if (count > 0 && unpack->framesUsed) {
                        memset(dest, 0, count * sizeof(*dest));
                    }
                    unpack->frames = 0;
                    count = 0;
                }
            } else {
                count -= decoded;
            }
        } while (count > 0);
    }
    return total;
}

// Releases the decoder held by the MT packet stream.
void SFILTER_unpackmtpfrestore(void *state) {
    MTUNPACKPFSTATE *unpack = (MTUNPACKPFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}

// Binds the MT decoder to a packet channel and clears consumption for the first fill.
void SFILTER_unpackmtpfinit(void *state, UNPACKINITPARAMS *params) {
    MTUNPACKPFSTATE *unpack = (MTUNPACKPFSTATE *)state;
    unpack->link.filter = SFILTER_unpackmtpf;
    unpack->packet = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    unpack->channel = SNDDRV_getsamplechan(params->voice);
    unpack->samples = 0;
    unpack->packetFrame = 0;
    unpack->format = params->format;
    unpack->frames = params->frames;
    unpack->link.restore = SFILTER_unpackmtpfrestore;
    unpack->decoder = new Snd::CMTBLKDecf;
    unpack->framesUsed = 0;
}

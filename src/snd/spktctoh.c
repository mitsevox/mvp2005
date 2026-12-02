// Both SN maps place this voice lookup in spktctoh.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"

// Finds the packet player handling a voice. Returns -1 when the voice has no packet player.
int SNDPKTPLAYI_voicetopackethandle(int voice) {
    for (int packetinstancehandle = 0; packetinstancehandle < sndgs.sso.set.maxstreams; ++packetinstancehandle) {
        SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
        if (channel && SNDVOICEI_get(channel->shandle) == voice) {
            return packetinstancehandle;
        }
    }
    return -1;
}

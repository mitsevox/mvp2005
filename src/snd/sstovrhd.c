// Both SN maps place the stream storage queries in sstovrhd.o.
#include "sndstream.h"

// Returns the storage for the tap's channel, requests, output levels, and packet queue.
int SNDSTRM_overheadtap(int maxrequests, int maxchunks) {
    int overhead = lbl_80625448 * sizeof(Snd::SNDSTREAMFXVOLUME) + sizeof(SNDSTREAMCHANNEL);
    overhead += maxrequests * sizeof(Snd::SNDSTREAMREQUEST);
    int packetOverhead = SNDPKTPLAY_overhead(maxchunks);
    return overhead + packetOverhead;
}

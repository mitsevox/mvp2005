// Both SN maps place the stream storage queries in sstovrhd.o.
#include "sndstream.h"
#include "realcore/realfile/stream_overhead.h"

// Returns the storage for the tap's channel, requests, output levels, and packet queue.
int SNDSTRM_overheadtap(int maxrequests, int maxchunks) {
    int overhead = lbl_80625448 * sizeof(Snd::SNDSTREAMFXVOLUME) + sizeof(SNDSTREAMCHANNEL);
    overhead += maxrequests * sizeof(Snd::SNDSTREAMREQUEST);
    int packetOverhead = SNDPKTPLAY_overhead(maxchunks);
    return overhead + packetOverhead;
}

// Includes the byte stream's request table and its one filter and tap.
int SNDSTRM_overhead(int maxrequests, int maxchunks) {
    int tapOverhead = SNDSTRM_overheadtap(maxrequests, maxchunks);
    return tapOverhead + STREAM_overhead(maxrequests + 2, 1, 1);
}

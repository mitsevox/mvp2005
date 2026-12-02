#include "snd/sndstream.h"

// Creates a sound stream with its own file stream.
int SNDSTRM_create(SNDPLAYOPTS *pspo, int maxrequests, int maxchunks, void *pmem, int memsize) {
    return SNDSTRMI_create(pspo, maxrequests, maxchunks, pmem, memsize, 0, 0);
}

// Queues a file path as the source for a stream request.
int SNDSTRM_queuefile(int sndstreamhandle, int holdtime, char *filename, int offset) {
    return SNDSTRMI_queue(sndstreamhandle, holdtime, filename, offset, 0);
}

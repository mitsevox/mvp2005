// Both SN maps place this queue entry point in sstqreqi.o.
#include "snd/cmn/sndcmn.h"

// Attaches an existing file-stream request to a sound stream.
extern "C" int SNDSTRM_queuerequestid(int sndstreamhandle, int holdtime, STREAMREQUESTID requestid) {
    return SNDSTRMI_queue(sndstreamhandle, holdtime, 0, requestid, 2);
}

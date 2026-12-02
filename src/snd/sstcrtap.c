// Both SN maps place the tap creator in sstcrtap.o. Neighboring ownership remains provisional.
#include "snd/cmn/sndcmn.h"

// Creates a sound stream backed by an existing file stream.
extern "C" int SNDSTRM_createtap(STREAMHANDLE streamhandle, SNDPLAYOPTS *pspo, int maxrequests, int maxchunks, void *pmem, int memsize) {
    return SNDSTRMI_create(pspo, maxrequests, maxchunks, pmem, memsize, streamhandle, 1);
}

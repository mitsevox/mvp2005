#include "vp6decoder.h"
#include "frameini.h"

// Release playback state, including the decoded frames and fragment buffers.
int VP6_StopDecoder(PB_INSTANCE **pbi)
{
    if (*pbi != 0) {
        VP6_DeleteQuantizer(&(*pbi)->quantizer);
        DeletePostProcInstance(&(*pbi)->postProc);
        VP6_DeleteFragmentInfo(*pbi);
        VP6_DeleteFrameInfo(*pbi);
        VP6_DeletePBInstance(pbi);
    }
    return 1;
}

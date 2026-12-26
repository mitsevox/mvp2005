// What the movie player asks of EA's other libraries.
#include "audioplayer.h"
#include "snd/sndo.h"

namespace RCMP {

// Checks the current sound request while holding the SND critical section.
int AUDIO_PLAYER::IsAudioFinished() {
    SNDREQUESTSTATUS request;
    SNDSTREAMSTATUS stream;
    SNDSYS_entercritical();
    if (SNDSTRM_status(mStreamHandle, &stream) >= 0 &&
        SNDSTRM_requeststatus(stream.currentrequest, &request) >= 0) {
        SNDSYS_leavecritical();
        return request.timetoend == 0;
    }
    SNDSYS_leavecritical();
    return 0;
}

}

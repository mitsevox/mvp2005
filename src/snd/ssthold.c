// Both SN maps place the hold setter in ssthold.o. The preceding and following ownership remain provisional.
#include "snd/cmn/sndcmn.h"

// Updates the request's signed hold time under the audio critical section.
int SNDSTRM_modifyhold(int sndrequesthandle, int holdtime) {
    SNDSYS_entercritical();
    int result = -8;
    Snd::SNDSTREAMREQUEST *request = SNDSTRMI_getrequestptr(sndrequesthandle);
    if (request) {
        request->holdtime = (short)holdtime;
        result = 0;
    }
    SNDSYS_leavecritical();
    return result;
}

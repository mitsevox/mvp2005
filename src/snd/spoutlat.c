// Both SN maps place this query in spoutlat.o. The preceding split remains provisional.
#include "snd/cmn/sndcmn.h"

int SNDPLATFORM_outputlatency();

// Reports the platform's output latency once the sound system is installed.
extern "C" int SNDPROFILE_outputlatency() {
    if (!sndgs.installed) {
        return 0;
    }
    return SNDPLATFORM_outputlatency();
}

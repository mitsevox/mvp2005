#include "snd/cmn/sndcmn.h"

// A handle is finished once it no longer resolves to an active voice.
extern "C" int SNDover(int handle) {
    return SNDVOICEI_get(handle) < 0;
}

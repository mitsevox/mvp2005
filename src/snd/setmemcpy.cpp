// The memory copy that the Coda decoders use.
#include "snd/cmn/sndunpack.h"

#include <string.h>

// The memory copy that the decoders use.
void *(*gDecoderMemCpy)(void *, const void *, unsigned int) = memcpy;

namespace Snd {

// Supplies the buffer-copy routine shared by the Coda decoder stages.
int Coda::System::SetMemCpy(void *(*copy)(void *, const void *, unsigned int)) {
    gDecoderMemCpy = copy;
    return 0;
}

}

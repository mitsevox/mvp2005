// The mixer installs these Coda callbacks through the existing provisional split.
#include "snd/cmn/sndunpack.h"

#include <string.h>

// The memory copy that the decoders use.
void *(*gDecoderMemCpy)(void *, const void *, unsigned int) = memcpy;

// What the Coda decoder gets its work memory from, and gives it back to.
void *(*lbl_806AA884)(unsigned int);
void (*lbl_806AA888)(void *);

namespace Snd {

// Installs the allocator for Coda decoder work memory.
void CODASetNew(void *(*allocate)(unsigned int)) {
    lbl_806AA884 = allocate;
}

// Installs the release callback for Coda decoder work memory.
void CODASetDelete(void (*release)(void *)) {
    lbl_806AA888 = release;
}

// Supplies the buffer-copy routine shared by the Coda decoder stages.
int Coda::System::SetMemCpy(void *(*copy)(void *, const void *, unsigned int)) {
    gDecoderMemCpy = copy;
    return 0;
}

}

// What the Coda decoders get their work memory from.
#include "snd/cmn/sndunpack.h"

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

}

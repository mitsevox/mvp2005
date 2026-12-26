// What the Coda decoders get their work memory from.
#include "snd/cmn/sndunpack.h"

// What the Coda decoder gets its work memory from, and gives it back to.
void *(*Snd::CODANew)(unsigned int);
void (*Snd::CODADelete)(void *);

namespace Snd {

// Installs the allocator for Coda decoder work memory.
void CODASetNew(void *(*allocate)(unsigned int)) {
    Snd::CODANew = allocate;
}

// Installs the release callback for Coda decoder work memory.
void CODASetDelete(void (*release)(void *)) {
    Snd::CODADelete = release;
}

}

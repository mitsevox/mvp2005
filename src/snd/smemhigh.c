#include "snd/cmn/sndcmn.h"

// Reports the greatest fraction of the sound heap used, as an integer percentage.
int SNDMEM_gethighwater() {
    return (sndgs.mm->heapsize - sndgs.mm->lowmark) * 100 / sndgs.mm->heapsize;
}

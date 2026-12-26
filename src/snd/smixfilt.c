// Puts filters on a voice of the mixer.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Installs a custom filter in the selected software voice's chain.
extern "C" void MIX_filteradd(int index, int channel, SNDFILTERDEF *filter) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    SNDFILTERLINK *link = (SNDFILTERLINK *)SNDMEMI_allocz(filter->statesize);
    filter->filterinit(link, filter->id, channel);
    link->priority = filter->priority;
    link->filter = filter->filter;
    link->restore = filter->filterrestore;
    link->channel = 0;
    SFILTER_add(&voice->filter, link);
}

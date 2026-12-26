// Related builds name this routine. The original object name remains unresolved.
#include "snd/sndo.h"

// Start a sound at full volume, with a centered bend, middle C and neutral rate multipliers.
int SNDplaysetdef(SNDPLAYOPTS *pspo)
{
    pspo->vol = pspo->velocity = pspo->drylevel = 127;
    pspo->bend = 64;
    pspo->keynum = 60;
    pspo->elevation = pspo->azimuth = pspo->fxlevel0 = pspo->highpasscutoff = 0;
    pspo->pitchmult = 0x1000;
    pspo->timemult = 0x1000;
    pspo->tempomult = 0x1000;
    pspo->lowpasscutoff = 0xffff;
    return 0;
}

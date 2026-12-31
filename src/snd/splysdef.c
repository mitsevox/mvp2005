// The settings a sound starts with.
#include "snd/sndo.h"

// Start a sound at full volume, with a centered bend, middle C and neutral rate multipliers.
int SNDplaysetdef(SNDPLAYOPTS *pspo)
{
    pspo->keynum = 60;
    pspo->pitchmult = 0x1000;
    pspo->timemult = 0x1000;
    pspo->tempomult = 0x1000;
    pspo->lowpasscutoff = 0xffff;
    pspo->highpasscutoff = 0;
    pspo->velocity = 127;
    pspo->vol = 127;
    pspo->drylevel = 127;
    pspo->fxlevel0 = 0;
    pspo->bend = 64;
    pspo->azimuth = 0;
    pspo->elevation = 0;
    return 0;
}

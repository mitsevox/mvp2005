// The related maps place the speaker table routines in satospkr.o. Both edges remain provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// The memory of the speakers' gain tables, and each speaker's table: a gain for 256 angles of a source.
unsigned char *lbl_806AA4E4;
unsigned char *lbl_806AA4E8[6];

// Calculates equal-power gains for the two speakers bordering the source azimuth.
void SNDI_equalpower(SNDGAINPAIR *pair, float first, float second, float azimuth) {
    const float radiansPerDegree = 0.017453294f;
    first *= radiansPerDegree;
    second *= radiansPerDegree;
    azimuth *= radiansPerDegree;
    float angle = (azimuth - second) / (first - second) * 1.5707964f;
    pair->first = SNDI_sin(angle);
    pair->second = SNDI_cos(angle);
}

// Returns the precomputed gain for each speaker at the requested azimuth.
void SNDI_aztospkrvol(int azimuth, float *levels) {
    int angle = (azimuth >> 8) & 255;
    for (int i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        levels[i] = (unsigned int)lbl_806AA4E8[i][angle] * (1.0f / 255.0f);
    }
    if (Snd::gFoldDownTarget == Snd::FOLDDOWNTARGET_5POINT1) {
        levels[Snd::CHANNEL_LFE] = 0.0f;
    }
}

// Releases speaker gains while the mixer is excluded by the sound system lock.
void SNDI_freespkrtable() {
    SNDSYS_entercritical();
    if (lbl_806AA4E8) {
        SNDMEMI_free(lbl_806AA4E4);
    }
    SNDSYS_leavecritical();
}

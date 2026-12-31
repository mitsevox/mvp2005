// How loud a sound from a given direction is in each speaker.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// The memory of the speakers' gain tables, and each speaker's table: a gain for 256 angles of a source.
unsigned char *sndaztospkr_buf;

unsigned char *sndaztospkr[6];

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

// Packs a gain of 0 to 1 into the byte the speaker table keeps.
static inline unsigned char GainToByte(float gain) {
    return SNDI_ftoiround(gain * 255.0f);
}

// Works out each speaker's gain for 256 angles of a source around the listener. A source sounds from the
// two speakers it stands between, and past the last speaker from the last and the first.
void SNDI_precalcaztospkrvol() {
    SNDGAINPAIR gains;
    int i;

    SNDSYS_entercritical();
    sndaztospkr_buf = (unsigned char *)SNDMEMI_allocz(sndgs.sso.set.outputchannels * 256);
    SNDSYS_leavecritical();
    for (i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        sndaztospkr[i] = sndaztospkr_buf + i * 256;
    }

    for (int angle = 0; angle <= 255; ++angle) {
        float azimuth = Snd::Util::Az65536To360(angle << 8);
        if (sndgs.sso.set.outputchannels == 1) {
            sndaztospkr[0][angle] = 127;
            continue;
        }
        for (i = 0; i < sndgs.sso.set.outputchannels; ++i) {
            sndaztospkr[i][angle] = 0;
        }
        if (azimuth <= lbl_8069CBA8[0]) {
            if (sndgs.sso.set.outputchannels > 4) {
                SNDI_equalpower(&gains, lbl_8069CBA8[0], lbl_8069CBA8[1], azimuth);
                sndaztospkr[0][angle] = GainToByte(gains.first);
                sndaztospkr[1][angle] = GainToByte(gains.second);
            } else {
                SNDI_equalpower(&gains, lbl_8069CBA8[0], lbl_8069CBA8[sndgs.sso.set.outputchannels - 1] - 360.0f, azimuth);
                sndaztospkr[0][angle] = GainToByte(gains.first);
                sndaztospkr[sndgs.sso.set.outputchannels - 1][angle] = GainToByte(gains.second);
            }
        } else if (azimuth >= lbl_8069CBA8[sndgs.sso.set.outputchannels - 1]) {
            SNDI_equalpower(&gains, lbl_8069CBA8[0], lbl_8069CBA8[sndgs.sso.set.outputchannels - 1] - 360.0f, azimuth - 360.0f);
            sndaztospkr[0][angle] = GainToByte(gains.first);
            sndaztospkr[sndgs.sso.set.outputchannels - 1][angle] = GainToByte(gains.second);
        } else {
            for (i = 0; i < sndgs.sso.set.outputchannels; ++i) {
                if (azimuth >= lbl_8069CBA8[i] && azimuth <= lbl_8069CBA8[i + 1]) {
                    SNDI_equalpower(&gains, lbl_8069CBA8[i], lbl_8069CBA8[i + 1], azimuth);
                    sndaztospkr[i][angle] = GainToByte(gains.first);
                    sndaztospkr[i + 1][angle] = GainToByte(gains.second);
                }
            }
        }
    }
}

// Returns the precomputed gain for each speaker at the requested azimuth.
void SNDI_aztospkrvol(int azimuth, float *levels) {
    int angle = (azimuth >> 8) & 255;
    for (int i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        levels[i] = (unsigned int)sndaztospkr[i][angle] * (1.0f / 255.0f);
    }
    if (Snd::gFoldDownTarget == Snd::FOLDDOWNTARGET_5POINT1) {
        levels[Snd::CHANNEL_LFE] = 0.0f;
    }
}

// Releases speaker gains while the mixer is excluded by the sound system lock.
void SNDI_freespkrtable() {
    SNDSYS_entercritical();
    if (sndaztospkr) {
        SNDMEMI_free(sndaztospkr_buf);
    }
    SNDSYS_leavecritical();
}

// Sets the angle of each speaker, and the angles of a sound's channels, for the number of speakers in use.
void SNDI_spkrconfig() {
    if (lbl_8069CBBC == 1) {
        Snd::gFoldDownTarget = Snd::FOLDDOWNTARGET_MONO;
        lbl_8069CBA8[0] = 0.0f;
    } else if (lbl_8069CBBC == 2) {
        Snd::gFoldDownTarget = Snd::FOLDDOWNTARGET_STEREO;
        lbl_8069CBA8[0] = 90.0f;
        lbl_8069CBA8[1] = 270.0f;
    } else if (lbl_8069CBBC == 4) {
        Snd::gFoldDownTarget = Snd::FOLDDOWNTARGET_QUAD;
        lbl_8069CBA8[0] = 45.0f;
        lbl_8069CBA8[1] = 135.0f;
        lbl_8069CBA8[2] = 225.0f;
        lbl_8069CBA8[3] = 315.0f;
    } else if (lbl_8069CBBC == 6) {
        Snd::gFoldDownTarget = Snd::FOLDDOWNTARGET_5POINT1;
        lbl_8069CBA8[0] = 0.0f;
        lbl_8069CBA8[1] = 45.0f;
        lbl_8069CBA8[2] = 135.0f;
        lbl_8069CBA8[3] = 225.0f;
        lbl_8069CBA8[4] = 315.0f;
    }

    if (sndgs.sso.set.outputchannels == 2) {
        sndgs.srcchancfg3d[1][0] = 0xC000;
        sndgs.srcchancfg3d[1][1] = 0x4000;
    } else {
        sndgs.srcchancfg3d[1][0] = 0xE000;
        sndgs.srcchancfg3d[1][1] = 0x2000;
    }
    sndgs.srcchancfg3d[2][0] = sndgs.sso.set.virtualspkrcfg3d[2][2];
    sndgs.srcchancfg3d[2][1] = sndgs.sso.set.virtualspkrcfg3d[2][0];
    sndgs.srcchancfg3d[2][2] = sndgs.sso.set.virtualspkrcfg3d[2][1];
    sndgs.srcchancfg3d[3][0] = 0xE000;
    sndgs.srcchancfg3d[3][1] = 0x2000;
    sndgs.srcchancfg3d[3][2] = 0xA000;
    sndgs.srcchancfg3d[3][3] = 0x6000;
    sndgs.srcchancfg3d[4][0] = 0xE000;
    sndgs.srcchancfg3d[4][1] = 0;
    sndgs.srcchancfg3d[4][2] = 0x2000;
    sndgs.srcchancfg3d[4][3] = 0xA000;
    sndgs.srcchancfg3d[4][4] = 0x6000;
    sndgs.srcchancfg3d[5][0] = 0xE000;
    sndgs.srcchancfg3d[5][1] = 0;
    sndgs.srcchancfg3d[5][2] = 0x2000;
    sndgs.srcchancfg3d[5][3] = 0xA000;
    sndgs.srcchancfg3d[5][4] = 0x6000;
    sndgs.srcchancfg3d[5][5] = 0;
}

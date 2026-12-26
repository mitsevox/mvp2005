// The maps place the speaker set-up in the same library; the name of its file is not known.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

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

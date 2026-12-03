// Both SN maps place the PCM unpacker registration in sinit16.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized 16-bit PCM unpackers.
extern "C" void MIXI_initunpack16() {
    lbl_806AA2D4.unpackInit[0] = SFILTER_unpackfinit;
    lbl_806AA2D4.unpackStateSize[0] = 0x2C;
    lbl_806AA2D4.unpackInit[1] = SFILTER_unpacklfinit;
    lbl_806AA2D4.unpackStateSize[1] = 0x30;
    lbl_806AA2D4.unpackInit[2] = SFILTER_unpackpfinit;
    lbl_806AA2D4.unpackStateSize[2] = 0x34;
}

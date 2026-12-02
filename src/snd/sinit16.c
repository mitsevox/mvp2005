// Both SN maps place the PCM unpacker registration in sinit16.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized 16-bit PCM unpackers.
extern "C" void MIXI_initunpack16() {
    lbl_806AA2D4.unpackInit[6] = SFILTER_unpackfinit;
    lbl_806AA2D4.unpackStateSize[6] = 0x2C;
    lbl_806AA2D4.unpackInit[7] = SFILTER_unpacklfinit;
    lbl_806AA2D4.unpackStateSize[7] = 0x30;
    lbl_806AA2D4.unpackInit[8] = SFILTER_unpackpfinit;
    lbl_806AA2D4.unpackStateSize[8] = 0x34;
}

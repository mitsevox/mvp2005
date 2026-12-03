// Both SN maps place the EA XA unpacker registration in sinitxa.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized EA XA unpackers.
extern "C" void MIXI_initunpackxa() {
    lbl_806AA2D4.unpackInit[3] = SFILTER_unpackxafinit;
    lbl_806AA2D4.unpackStateSize[3] = 0x2C;
    lbl_806AA2D4.unpackStateSize[4] = 0x54;
    lbl_806AA2D4.unpackInit[4] = SFILTER_unpackxalfinit;
    lbl_806AA2D4.unpackInit[5] = SFILTER_unpackxapfinit;
    lbl_806AA2D4.unpackStateSize[5] = 0x3C;
}

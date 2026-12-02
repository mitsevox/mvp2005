// Both SN maps place the EA XA unpacker registration in sinitxa.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized EA XA unpackers.
extern "C" void MIXI_initunpackxa() {
    lbl_806AA2D4.unpackInit[9] = SFILTER_unpackxafinit;
    lbl_806AA2D4.unpackStateSize[9] = 0x2C;
    lbl_806AA2D4.unpackStateSize[10] = 0x54;
    lbl_806AA2D4.unpackInit[10] = SFILTER_unpackxalfinit;
    lbl_806AA2D4.unpackInit[11] = SFILTER_unpackxapfinit;
    lbl_806AA2D4.unpackStateSize[11] = 0x3C;
}

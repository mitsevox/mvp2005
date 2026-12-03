// Both SN maps place the MT unpacker registration in sinitut.o.
#include "snd/cmn/sndunpack.h"

// Registers MT unpackers for the two stream-format groups using the decoder.
extern "C" void MIXI_initunpackmt() {
    lbl_806AA2D4.unpackInit[9] = lbl_806AA2D4.unpackInit[6] = SFILTER_unpackmtfinit;
    lbl_806AA2D4.unpackStateSize[9] = lbl_806AA2D4.unpackStateSize[6] = 0x2C;
    lbl_806AA2D4.unpackInit[11] = lbl_806AA2D4.unpackInit[8] = SFILTER_unpackmtpfinit;
    lbl_806AA2D4.unpackStateSize[11] = lbl_806AA2D4.unpackStateSize[8] = 0x3C;
    lbl_806AA2D4.unpackInit[10] = lbl_806AA2D4.unpackInit[7] = SFILTER_unpackmtlfinit;
    lbl_806AA2D4.unpackStateSize[10] = lbl_806AA2D4.unpackStateSize[7] = 0x30;
}

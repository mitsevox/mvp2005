// Both SN maps place the MT unpacker registration in sinitut.o.
#include "snd/cmn/sndunpack.h"

// Registers MT unpackers for the two stream-format groups using the decoder.
extern "C" void MIXI_initunpackmt() {
    lbl_806AA2D4.unpackInit[15] = lbl_806AA2D4.unpackInit[12] = SFILTER_unpackmtfinit;
    lbl_806AA2D4.unpackStateSize[15] = lbl_806AA2D4.unpackStateSize[12] = 0x2C;
    lbl_806AA2D4.unpackInit[17] = lbl_806AA2D4.unpackInit[14] = SFILTER_unpackmtpfinit;
    lbl_806AA2D4.unpackStateSize[17] = lbl_806AA2D4.unpackStateSize[14] = 0x3C;
    lbl_806AA2D4.unpackInit[16] = lbl_806AA2D4.unpackInit[13] = SFILTER_unpackmtlfinit;
    lbl_806AA2D4.unpackStateSize[16] = lbl_806AA2D4.unpackStateSize[13] = 0x30;
}

// Both SN maps place the MT unpacker registration in sinitut.o.
#include "snd/cmn/sndunpack.h"

// Registers MT unpackers for the two stream-format groups using the decoder.
extern "C" void MIXI_initunpackmt() {
    lbl_806AA2D4.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_ONCE] =
        lbl_806AA2D4.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_ONCE] = SFILTER_unpackmtfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_ONCE] =
        lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_ONCE] = 0x2C;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_PACKETS] =
        lbl_806AA2D4.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_PACKETS] = SFILTER_unpackmtpfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_PACKETS] =
        lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_PACKETS] = 0x3C;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_LOOP] =
        lbl_806AA2D4.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_LOOP] = SFILTER_unpackmtlfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_LOOP] =
        lbl_806AA2D4.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_LOOP] = 0x30;
}

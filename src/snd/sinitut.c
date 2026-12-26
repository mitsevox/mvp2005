#include "snd/cmn/sndunpack.h"

// Registers MT unpackers for the two stream-format groups using the decoder.
extern "C" void MIXI_initunpackmt() {
    sndmix.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_ONCE] =
        sndmix.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_ONCE] = SFILTER_unpackmtfinit;
    sndmix.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_ONCE] =
        sndmix.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_ONCE] = 0x2C;
    sndmix.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_PACKETS] =
        sndmix.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_PACKETS] = SFILTER_unpackmtpfinit;
    sndmix.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_PACKETS] =
        sndmix.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_PACKETS] = 0x3C;
    sndmix.unpackInit[MIX_FORMAT_MT5][MIX_UNPACK_LOOP] =
        sndmix.unpackInit[MIX_FORMAT_MT10][MIX_UNPACK_LOOP] = SFILTER_unpackmtlfinit;
    sndmix.unpackStateSize[MIX_FORMAT_MT5][MIX_UNPACK_LOOP] =
        sndmix.unpackStateSize[MIX_FORMAT_MT10][MIX_UNPACK_LOOP] = 0x30;
}

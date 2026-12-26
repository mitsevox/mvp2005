#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized EA XA unpackers.
extern "C" void MIXI_initunpackxa() {
    sndmix.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_ONCE] = SFILTER_unpackxafinit;
    sndmix.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_ONCE] = 0x2C;
    sndmix.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_LOOP] = 0x54;
    sndmix.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_LOOP] = SFILTER_unpackxalfinit;
    sndmix.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_PACKETS] = SFILTER_unpackxapfinit;
    sndmix.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_PACKETS] = 0x3C;
}

// Both SN maps place the EA XA unpacker registration in sinitxa.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized EA XA unpackers.
extern "C" void MIXI_initunpackxa() {
    lbl_806AA2D4.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_ONCE] = SFILTER_unpackxafinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_ONCE] = 0x2C;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_LOOP] = 0x54;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_LOOP] = SFILTER_unpackxalfinit;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_EAXA][MIX_UNPACK_PACKETS] = SFILTER_unpackxapfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_EAXA][MIX_UNPACK_PACKETS] = 0x3C;
}

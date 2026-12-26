// Both SN maps place the PCM unpacker registration in sinit16.o.
#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized 16-bit PCM unpackers.
extern "C" void MIXI_initunpack16() {
    lbl_806AA2D4.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_ONCE] = SFILTER_unpackfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_ONCE] = 0x2C;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_LOOP] = SFILTER_unpacklfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_LOOP] = 0x30;
    lbl_806AA2D4.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_PACKETS] = SFILTER_unpackpfinit;
    lbl_806AA2D4.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_PACKETS] = 0x34;
}

#include "snd/cmn/sndunpack.h"

// Installs the one-shot, looping and packetized 16-bit PCM unpackers.
extern "C" void MIXI_initunpack16() {
    sndmix.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_ONCE] = SFILTER_unpackfinit;
    sndmix.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_ONCE] = 0x2C;
    sndmix.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_LOOP] = SFILTER_unpacklfinit;
    sndmix.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_LOOP] = 0x30;
    sndmix.unpackInit[MIX_FORMAT_PCM16][MIX_UNPACK_PACKETS] = SFILTER_unpackpfinit;
    sndmix.unpackStateSize[MIX_FORMAT_PCM16][MIX_UNPACK_PACKETS] = 0x34;
}

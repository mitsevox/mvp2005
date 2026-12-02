// Both SN maps place the GameCube sound driver in snddrv.o.
// Its retail edges remain provisional beside 0x803AE124 and 0x803B1320.
#include "snd/cmn/sndarammem.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

struct OSMutex;

extern "C" {
void DCFlushRange(void *address, unsigned long size);
void OSInitMutex(OSMutex *mutex);
void OSLockMutex(OSMutex *mutex);
void OSUnlockMutex(OSMutex *mutex);
}

extern OSMutex lbl_806AA030;

// Returns a finished mixer voice to its reserved range.
void SNDDRV_mixvoicefree(int voice) {
    SNDVOICEI_free(voice + sndgs.sso.set.voicesdsp);
}

// Supplies the voice range for the playback location requested by the allocator.
void SNDPLATFORM_getvoicerange(int playloc, int *minimum, int *maximum) {
    if (playloc & 0x200) {
        *minimum = 0;
        *maximum = sndgs.sso.set.voicesdsp;
    } else if (playloc & SND_PLAYLOC_MAINCPU) {
        *minimum = sndgs.sso.set.voicesdsp;
        *maximum = sndgs.voicestotal;
    }
}

// Resolves a timbre's sample address relative to the first payload in its bank.
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *header, char *data, int *firstOffset) {
    if (!*firstOffset) {
        *firstOffset = header->sampleoffset[0];
    }
    *header->paudioramaddr = (int)(data + (header->sampleoffset[0] - *firstOffset));
    return 0;
}

// Looks up the controlling voice and uses the voice itself for a standalone sample.
int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *channel = &sndgs.chan[voice];
    short master = channel->masterchan;
    if (master == -1) {
        return voice;
    }
    return master;
}

// Returns the packet channel within a multichannel sample, with channel zero as the default.
int SNDDRV_getsamplechan(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *entry = &sndgs.chan[voice];
    short master = entry->masterchan;
    if (master == -1) {
        return 0;
    }
    entry = &sndgs.chan[master];
    for (int channel = 1; channel < 6; ++channel) {
        if (entry->voices[channel] == voice) {
            return channel;
        }
    }
    return 0;
}

// Reports how much memory the GameCube packet player needs for its private state.
int SNDPLATFORM_packetoverhead() {
    return 0x25E4;
}

// Returns the platform latency correction consumed by the public SND latency query.
int SNDPLATFORM_outputlatency() {
    return -15;
}

// Delegates ARAM allocation to the installed callback or falls back to the built-in pool.
unsigned int SNDPLATFORM_memalloc(int, int size) {
    size = (size + 31) & ~31;
    if (sndgs.sso.vec.aramalloc) {
        return sndgs.sso.vec.aramalloc(size);
    }
    return SNDARAM_alloc(size);
}

// Returns the sample range to the same allocation service used for downloads.
unsigned int SNDPLATFORM_memfree(int, unsigned int address) {
    if (!sndgs.sso.vec.aramfree) {
        SNDARAM_free(address);
    } else {
        sndgs.sso.vec.aramfree(address);
    }
    return 0;
}

// Flushes CPU writes before handing the sample data to the ARAM transfer queue.
int SNDPLATFORM_download(int, void *source, void *destination, int size) {
    DCFlushRange(source, size);
    return SNDDRV_dmapost(0, source, destination, size, -1);
}

// Creates the GameCube mutex that serializes changes to the sound state.
void SNDI_mutexalloc() {
    OSInitMutex(&lbl_806AA030);
}

// Leaves the driver-owned GameCube mutex storage in place during sound shutdown.
void SNDI_mutexfree() {}

// Acquires the shared sound-state lock.
void SNDI_mutexlock() {
    OSLockMutex(&lbl_806AA030);
}

// Releases the shared sound-state lock.
void SNDI_mutexunlock() {
    OSUnlockMutex(&lbl_806AA030);
}

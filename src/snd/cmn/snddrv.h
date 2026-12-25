#ifndef SNDDRV_H
#define SNDDRV_H

#include "realcore/realsystem/osmutex.h"

struct SNDFILTERDEF;
struct ARQRequest;
struct _AXVPB;

// In progress. SDK AXVPB view used for the voice context, slot index and current address.
struct SNDDRVAXCURSOR {
    unsigned char pad00[0x14]; // SDK-owned voice state before its callback context.
    unsigned long userContext;
    unsigned long index;
    unsigned char pad1C[0x196]; // SDK-owned voice state before its current sample address.
    unsigned short currentAddressHi;
    unsigned short currentAddressLo;
};

// In progress. The DSP mixer retains the voice's pending gain and state updates.
struct SNDDRVMIXCHANNEL {
    _AXVPB *voice;
    unsigned int pending;
    int volume;
    unsigned int unk0C;
    unsigned int unk10;
    unsigned char pad14[0x1C]; // Mixer state before the current volume.
    unsigned short currentVolume;
    unsigned short pendingVolume;
    unsigned short left;
    unsigned short newLeft;
    unsigned short right;
    unsigned short newRight;
    unsigned short surround;
    unsigned short newSurround;
    unsigned short auxALeft;
    unsigned short newAuxALeft;
    unsigned short auxARight;
    unsigned short newAuxARight;
    unsigned short auxASurround;
    unsigned short newAuxASurround;
    unsigned short auxBLeft;
    unsigned short newAuxBLeft;
    unsigned short auxBRight;
    unsigned short newAuxBRight;
    unsigned short auxBSurround;
    unsigned short newAuxBSurround;
};

void SNDDRV_DSPMixerReleaseChannel(_AXVPB *voice);

// In progress. Driver-owned DSP voice state with an address in the format's DSP units.
struct SNDDRVAXVOICE {
    unsigned char pad00[0x18]; // Voice state before the sample start address.
    unsigned int startAddress;
    signed char packetSlot;
    unsigned char pad1D[2]; // State between the packet slot and deferred-release flag.
    unsigned char freeNextFrame;
    unsigned char pad20[4]; // State before the active and released flags.
    unsigned char active;
    unsigned char released;
    unsigned char pad26[0x16]; // State between the release flag and hardware voice pointer.
    _AXVPB *axvoice;
};

// In progress. The packet player owns six main-memory and six ARAM staging ranges.
struct SNDDRVPKTCHAN {
    unsigned char buffers[6][0x640];
    void *alignedBuffers[6];
    signed char voice;
    unsigned char pad2599[3]; // Other packet status bytes are unresolved.
    unsigned int aramBuffers[6];
    unsigned char pad25B4[0x30]; // Remaining packet playback state is unresolved.
};

// In progress. ARQ owns the request once posted, and the callback reads the owner.
struct SNDDRVREQUEST {
    ARQRequest *next;
    unsigned long owner;
    unsigned char pad08[0x18]; // Remaining SDK-owned request fields.
};

// Every queued ARAM transfer keeps the parameters needed to retry it.
struct SNDDRVTRANSFER {
    volatile int handle;
    SNDDRVREQUEST request;
    unsigned long priority;
    void *source;
    void *destination;
    unsigned long size;
    unsigned int tick;
    unsigned char pad38[8]; // Remaining transfer storage.
};

// In progress. Driver fields for voices, packet playback, DMA and the software mixer.
struct SNDDRVSTATE {
    SNDDRVAXVOICE voices[80];
    unsigned char pad1400[0x10]; // State between the voice records and packet pointers.
    SNDDRVPKTCHAN *packets[8];
    unsigned char pad1430[0x89B8]; // Driver state before the ARAM queue counters.
    unsigned long lastDmaHandle;
    int nextDmaHandle;
    unsigned char pad9DF0[0x40]; // State between the queue counters and transfer records.
    SNDDRVTRANSFER transfers[64];
    unsigned char padAE30[0x1000]; // State between the transfer records and mutex.
    OSMutex mutex;
    unsigned char padBE48[0x200]; // State between the mutex and mixer flags.
    unsigned char mixerActive;
    unsigned char pendingVoiceFrees;
    unsigned char padC04A[6]; // State between the activity flags and output pointers.
    void *outputAllocations[6];
    void *alignedOutputs[4];
    unsigned char padC078[0x48]; // Driver state after the output pointers.
};

extern "C" {
void MIX_filteradd(int voice, int channel, SNDFILTERDEF *filter);
void MIX_sethighpass(int voice, int cutoff);
void MIX_setlowpass(int voice, float factor);
void MIX_settimemult(int voice, int multiplier);
}

int SNDDRV_getmastervoice(int voice);
int SNDDRV_getsamplechan(int voice);
int SNDDRV_dmapost(unsigned long priority, void *source, void *destination, unsigned long size, int slot);
void SNDDRV_restoredma(int handle);

void SNDI_mutexalloc();
void SNDI_mutexfree();
void SNDI_mutexlock();
void SNDI_mutexunlock();

#endif

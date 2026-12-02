#ifndef SNDDRV_H
#define SNDDRV_H

struct SNDFILTERDEF;
struct ARQRequest;
struct _AXVPB;

// GameCube DSP voice state. The address base is in the format's DSP address units.
struct SNDDRVAXVOICE {
    unsigned char pad00[0x18];
    unsigned int startAddress;
    signed char packetSlot;
    unsigned char pad1D[2];
    unsigned char freeNextFrame;
    unsigned char pad20[4];
    unsigned char active;
    unsigned char released;
    unsigned char pad26[0x16];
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

// ARQ owns the request links and parameters once posted. The callback reads the owner.
struct SNDDRVREQUEST {
    ARQRequest *next;
    unsigned long owner;
    unsigned char pad08[0x18];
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

// In progress. The packet pointer table follows the driver's other state.
struct SNDDRVSTATE {
    SNDDRVAXVOICE voices[80];
    unsigned char pad1400[0x10];
    SNDDRVPKTCHAN *packets[8];
    unsigned char pad1430[0x89B8]; // Driver state before the ARAM queue counters.
    unsigned long lastDmaHandle;
    int nextDmaHandle;
    unsigned char pad9DF0[0x40];
    SNDDRVTRANSFER transfers[64];
    unsigned char padAE30[0x1000];
    unsigned char mutexStorage[0x18];
    unsigned char padBE48[0x200];
    unsigned char mixerActive;
    unsigned char pendingVoiceFrees;
    unsigned char padC04A[6];
    void *outputAllocations[6];
    void *alignedOutputs[4];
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

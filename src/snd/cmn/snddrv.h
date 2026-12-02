#ifndef SNDDRV_H
#define SNDDRV_H

struct SNDFILTERDEF;

// In progress. The packet player owns six main-memory and six ARAM staging ranges.
struct SNDDRVPKTCHAN {
    unsigned char buffers[6][0x640];
    void *alignedBuffers[6];
    signed char voice;
    unsigned char pad2599[3]; // Other packet status bytes are unresolved.
    unsigned int aramBuffers[6];
    unsigned char pad25B4[0x30]; // Remaining packet playback state is unresolved.
};

// In progress. Every queued ARAM transfer keeps its handle and submission tick.
struct SNDDRVTRANSFER {
    volatile int handle;
    unsigned char pad04[0x30]; // Request and transfer parameters.
    unsigned int tick;
    unsigned char pad38[8]; // Remaining transfer storage.
};

// In progress. The packet pointer table follows the driver's other state.
struct SNDDRVSTATE {
    unsigned char pad00[0x1410]; // DSP voice and other driver state.
    SNDDRVPKTCHAN *packets[8];
    unsigned char pad1430[0x8A00]; // Driver state before the list of ARAM transfers.
    SNDDRVTRANSFER transfers[64];
};

extern "C" {
void MIX_filteradd(int voice, int channel, SNDFILTERDEF *filter);
void MIX_sethighpass(int voice, int cutoff);
void MIX_setlowpass(int voice, float factor);
void MIX_settimemult(int voice, int multiplier);
}

int SNDDRV_getmastervoice(int voice);
int SNDDRV_getsamplechan(int voice);
int SNDDRV_dmapost(unsigned long direction, void *source, void *destination, unsigned long size, int slot);
void SNDDRV_restoredma(int handle);

void SNDI_mutexalloc();
void SNDI_mutexfree();
void SNDI_mutexlock();
void SNDI_mutexunlock();

#endif

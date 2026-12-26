#ifndef SNDDRV_H
#define SNDDRV_H

#include <dolphin/os.h>
#include <dolphin/ar.h>
#include <dolphin/ax.h>

struct CHANPUB;
struct SNDFILTERDEF;

// In progress. The DSP mixer keeps the levels a hardware voice has now and the ones it moves to.
struct SNDDRVMIXCHANNEL {
    _AXVPB *voice;
    unsigned int state; // SNDDRV_MIX_ flags.
    int volume;
    unsigned int unk0C;
    unsigned int unk10;
    unsigned char pad14[0x1C]; // Mixer state before the current volume.
    unsigned short currentVolume;
    unsigned short newVolume;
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

// These join the play locations of sndo.h.
enum {
    SND_PLAYLOC_DSP = 0x200,
    SND_PLAYLOC_SOUNDRAM = 0x308, // The devices that play from a memory of their own.
    SND_PLAYLOC_DEVICES = 0x70C,
    SND_PLAYLOC_SPACES = 0x60 // Not a device: how the sound stands in the room, as mono, stereo or surround.
};

// What the next mixer update has to do for a channel. A change of the pan ramps from one update to
// the next: the first update sends the steps, and the one after it settles on the new levels.
enum {
    SNDDRV_MIX_MUTED = 0x4,
    SNDDRV_MIX_NEW_VOLUME = 0x10000000,
    SNDDRV_MIX_SETTLE_VOLUME = 0x20000000,
    SNDDRV_MIX_NEW_PAN = 0x40000000,
    SNDDRV_MIX_SETTLE_PAN = 0x80000000
};

// For each of 256 azimuths, the levels of the four Pro Logic II speakers: left, right, left surround
// and right surround.
extern unsigned short SNDDRV_dolbypl2balances[256][4];

void SNDDRV_DSPMixerInit(int mode);
void SNDDRV_DSPMixerInitChannel(_AXVPB *voice, unsigned long flags, int volume, unsigned short auxA,
                                unsigned short auxB, float *levels, unsigned short azimuth, int isLfe);
void SNDDRV_DSPMixerReleaseChannel(_AXVPB *voice);
void SNDDRV_DSPMixerSetAuxBus(_AXVPB *voice, unsigned short gain, int bus);
void SNDDRV_DSPMixerSetPan(_AXVPB *voice, float *levels, unsigned short azimuth, int isLfe);
void SNDDRV_DSPMixerSetVol(_AXVPB *voice, int volume);
void SNDDRV_DSPMixerUpdate();

// In progress. Driver-owned DSP voice state with an address in the format's DSP units.
struct SNDDRVAXVOICE {
    float speakerGain[6];
    volatile unsigned int startAddress;
    signed char packetSlot;
    unsigned char pad1D[2]; // State between the packet slot and deferred-release flag.
    volatile unsigned char freeNextFrame;
    unsigned char pad20[4]; // State before the active and released flags.
    volatile unsigned char active;
    volatile unsigned char released;
    unsigned char pad26[0x16]; // State between the release flag and hardware voice pointer.
    _AXVPB *axvoice;
};

// The packet player's state for one stream. Each channel plays round and round through two half
// buffers in ARAM, and the driver refills the half that the hardware has just left.
struct SNDDRVPKTCHAN {
    unsigned char buffers[6][0x640];
    void *alignedBuffers[6];
    signed char voice;
    unsigned char half;
    signed char startDelay; // Counts down at each update. The voices start when it falls below 0.
    unsigned char numchan;
    unsigned int aramBuffers[6];
    int middle; // Where the second half starts, in the hardware's sample units.
    short frames[6]; // Packet frames in each half. Only the first two entries are used.
    char *samples[6];
    int bytes;
    int offset;
};

// Every queued ARAM transfer keeps the parameters needed to retry it.
struct SNDDRVTRANSFER {
    volatile int handle;
    ARQRequest request;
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
    float ticksPerUpdate;
    unsigned int silence;       // ARAM address of the silent sample.
    unsigned int silence16;     // The same place in the units of 16-bit samples.
    unsigned int silenceNibble; // The same place in the units of ADPCM samples.
    SNDDRVPKTCHAN *packets[32];
    unsigned char pad1490[0x10]; // State between the packet pointers and the block of silence.
    unsigned char silenceBuffer[0x620];
    void *alignedSilence;
    OSThread thread;
    OSThreadQueue threadQueue;
    unsigned char threadStack[0x8000];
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
    void *alignedOutputs[6];
    unsigned char padC078[0x40]; // Driver state after the output pointers.
};

extern SNDDRVSTATE snddrv;

extern "C" {
void MIX_filteradd(int voice, int channel, SNDFILTERDEF *filter);
void MIX_sethighpass(int voice, int cutoff);
void MIX_setlowpass(int voice, float factor);
void MIX_settimemult(int voice, int multiplier);
}

enum {
    SNDDRV_PRIORITY_MAX = 101 // The priority that the voices of a stream get.
};

int SNDDRV_allocateaxvoice(int voice);
void SNDDRV_freeaxvoice(int voice, int freeMode);
void SNDDRV_audiocallback(void *data, void *context);
void SNDDRV_fillbufwithpackets(int slot, SNDDRVPKTCHAN *packet, CHANPUB *channel);
void *SNDDRV_thread(void *argument);
int SNDDRV_getmastervoice(int voice);
int SNDDRV_getsamplechan(int voice);
int SNDDRV_dmapost(unsigned long priority, void *source, void *destination, unsigned long size, int slot);
void SNDDRV_restoredma(int handle);

// Whether the whole driver starts and stops, or only the hardware.
enum StartMode {
    STARTMODE_FULL = 0
};

extern unsigned int lbl_8069CAD4; // The tick up to which the variable timers have to run.

void iSNDserve();
void SNDSYSI_100hzserver();
void SNDSYSI_variabletimerservice();
int SNDPLATFORM_init(StartMode mode);
int SNDPLATFORM_restore(StartMode mode);
void SNDI_mutexalloc();
void SNDI_mutexfree();
void SNDI_mutexlock();
void SNDI_mutexunlock();

#endif

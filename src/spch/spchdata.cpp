// The speech library's shared state: what the game lends it, the loaded banks and databases, the
// events that wait, and what each channel said last.
#include "spch.h"

SPCHAllocateCallback gSpchAllocate = 0;

SPCHReleaseCallback gSpchRelease = 0;

SPCHHostCallbacks gExtVecs = {0};

int gSPCH_Initialized = 0;

SPCHBankEntry* gVoxBanks = 0; // Sorted by bank and subbank.

int gUniqueBankHandle = 0;

int gNumBanks = 0;

int gBankCount = 0;

SPCHAddEventCallback gSPCH_AddEvent = 0;

int gClearCycle = 1; // Every sample of a bank with cycles plays once before any plays again.

SPCHCallbacks gCallbacks;

EventDatInfo gEventDats[SPCH_CHANNELS];

SPCHEventQueue gVoxEvents;

SPCHChannelHistory gVoxInGame[SPCH_CHANNELS];

unsigned int gGameNum;

int gDataRate;

int gFilterSetting[SPCH_CHANNELS]; // 1 while a channel speaks only what its databases' filters allow.

unsigned int gPreLoadTicks;

unsigned int gLastTick;

unsigned short gLastSubTick;

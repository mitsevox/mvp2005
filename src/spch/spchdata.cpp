// The speech library's shared state: what the game lends it, the loaded banks and databases, the
// events that wait, and what each channel said last.
#include "spch.h"

SPCHAllocateCallback gSpchAllocate = 0;

SPCHReleaseCallback gSpchRelease = 0;

SPCHHostCallbacks gSpchHost = {0};

int gSpchInitialized = 0;

SPCHBankEntry* gSpchBanks = 0; // Sorted by bank and subbank.

int gSpchNextBankHandle = 0;

int gSpchBankCapacity = 0;

int gSpchBankCount = 0;

SPCHAddEventCallback SPCH_AddEvent = 0;

int gSpchUseCycles = 1; // Every sample of a bank with cycles plays once before any plays again.

SPCHCallbacks gSpchCallbacks;

EventDatInfo gSpchEventDats[SPCH_CHANNELS];

SPCHEventQueue gSpchQueue;

SPCHChannelHistory gSpchHistory[SPCH_CHANNELS];

unsigned int gSpchCycle;

int gSpchBytesPerSecond;

int gSpchChannelFilters[SPCH_CHANNELS]; // 1 while a channel speaks only what its databases' filters allow.

unsigned int gSpchQueueLookahead;

unsigned int gSpchLastEventTick;

unsigned short gSpchLastEventSequence;

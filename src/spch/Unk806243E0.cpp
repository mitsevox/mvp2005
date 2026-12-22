// The speech library's shared state: what the game lends it, the loaded banks and databases, the
// events that wait, and what each channel says next. The file's name is ours.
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
int gSpchAddingEvent = 0;
int gSpchPlaying = 0;
int gSpchPickWeightScales[8] = {1, 4, 16, 64, 256, 1024, 4096, 16384};
unsigned int gSpchRandomState[6] = {0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64};
int gSpchRandomHistoryHead = 0;
char gSpchVersion[64] = "SPCHAUTHOR:  TLBuild, Wednesday 04:26PM Oct 13, 2004, V3.18.01";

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
SPCHSentenceChoice gSpchChoices[SPCH_CHANNELS];
SPCHRandomPick gSpchRandomHistory[32];

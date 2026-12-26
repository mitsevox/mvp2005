// Starts and stops the speech library, and takes the memory it uses from the game.
#include "spch.h"

// Gives the library the game's routines for allocating and releasing memory.
void SPCH_SetMemoryCallbacks(SPCHAllocateCallback allocate, SPCHReleaseCallback release) {
    gSpchAllocate = allocate;
    gSpchRelease = release;
}

// Allocates memory through the game. Fails until the game has given its routine.
void* iSPCH_MemAlloc(unsigned int size) {
    void* memory = 0;
    if (gSpchAllocate != 0) {
        memory = gSpchAllocate(size);
    }
    return memory;
}

// Gives memory back to the game.
void iSPCH_MemFree(void* memory) {
    if (gSpchRelease != 0) {
        gSpchRelease(memory);
    }
}

// Forgets which event each channel spoke last and how often it was repeated.
void iSPCH_InitInGame(void) {
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        gVoxInGame[i].event.event = 0xFFFF;
        gVoxInGame[i].repeats = 0;
    }
}

// Returns how many bytes a second of speech takes in the given encoding.
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType compression) {
    int byteRate = sampleRate * sampleBits / 8;
    switch (compression) {
    case COMPRESSION_NONE:
        break;
    case COMPRESSION_TEN_TO_ONE:
        byteRate /= 10;
        break;
    case COMPRESSION_SEVEN_TO_TWO:
        byteRate = byteRate * 2 / 7;
        break;
    }
    return byteRate;
}

// Gives the library the game's routines for testing a speech rule and for hearing that one was used.
void SPCH_SetRuleCallbacks(SPCHRuleTestCallback testRule, SPCHRuleSetCallback setRule) {
    if (gSPCH_Initialized == SPCH_INITIALIZED) {
        gCallbacks.testRule = testRule;
        gCallbacks.setRule = setRule;
    }
}

// Forgets every call back into the game.
void iSPCH_ClearCallbacks(void) {
    gCallbacks.requestSample = 0;
    gCallbacks.testRule = 0;
    gCallbacks.setRule = 0;
    gCallbacks.filterEvent = 0;
    gCallbacks.retryEvent = 0;
}

// Gives the library the game's routine that can veto an event.
void SPCH_SetEventFilter(SPCHEventFilterCallback filter) {
    if (gSPCH_Initialized == SPCH_INITIALIZED) {
        gCallbacks.filterEvent = filter;
    }
}

// Starts the library with the game's routine for playing a sample, a seed for its random choices and
// the data rate of the speech files. Fails until the game has lent it memory routines.
int SPCH_Init(SPCHSampleRequestCallback requestSample, unsigned int seed, int bytesPerSecond) {
    spchlibauthor[0] = 'S';
    if (gSpchAllocate != 0 && gSpchRelease != 0) {
        iSPCH_ClearCallbacks();
        gCallbacks.requestSample = requestSample;
        gGameNum = seed;
        gDataRate = bytesPerSecond;
        gSPCH_AddEvent = SPCH_AddEventV;
        iSPCH_InitRandom(seed);
        iSPCH_InitSentenceChoice();
        SPCH_SetQueueLookahead(0);
        for (int i = 0; i < SPCH_CHANNELS; i++) {
            gFilterSetting[i] = 0;
        }
        iSPCH_InitEventDat();
        iSPCH_InitInGame();
        iSPCH_InitBankTable();
        iSPCH_InitEventQueue();
        gSPCH_Initialized = SPCH_INITIALIZED;
        return 1;
    }
    return 0;
}

// Stops the library: forgets the game's routines and the loaded banks and databases.
void SPCH_Shutdown(void) {
    if (gSPCH_Initialized == SPCH_INITIALIZED) {
        gSPCH_Initialized = 0;
        iSPCH_ClearCallbacks();
        iSPCH_ResetBankTable();
        iSPCH_InitEventDat();
    }
}

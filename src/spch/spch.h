#ifndef SPCH_H
#define SPCH_H

#include "spchsamp.h"

// Table offsets in the packed speech data are rounded up to whole words.
#define SPCH_ALIGN4(size) (((size) + 3) & ~3)

// Marks the library as initialized while SPCH_Init's setup is in force.
#define SPCH_INITIALIZED 0x1789A34

// The upper half of the version word of the databases this library can read, 3.18.
#define SPCH_DATA_VERSION 0x3120000

// A bit of a sample's or rule's selector byte that marks it as naming a sentence parameter.
#define SPCH_SENTENCE_PARM 0x80

// The match tests a phrase parameter can ask for instead of naming one of the event's parameters.
enum VoxMatchSource {
    VOXMATCH_NONE = 0,       // Any value of the sample is accepted.
    VOXMATCH_OUTPUT = 0xFE,  // The chosen sample's value is stored for later phrases and events.
    VOXMATCH_STORED = 0xFF   // The sample must agree with a value stored earlier.
};

// Selects an event in one of the loaded databases.
struct EventSpec {
    unsigned short event;
    unsigned char dataId;
    unsigned char bankKey;
};

// In progress. One parameter that a phrase's samples are matched against.
struct VoxMatchParm {
    unsigned int values; // One bit per value the phrase allows.
    unsigned char source; // A VoxMatchSource, or the number of the event parameter to match.
    unsigned char rule;   // The rule told about the chosen value, or 0xFF for none.
    unsigned char slot;   // Where a stored value is kept. SPCH_SENTENCE_PARM selects the sentence's own table.
    unsigned char unk07;  // Not read by the library.
};

// In progress. One part of a sentence, spoken by a sample from one bank.
struct VoxPhrase {
    unsigned short bank;
    unsigned char bankParm; // The event parameter that picks the subbank or the template.
    unsigned char bankType; // 0 names a bank, 1 adds a subbank from bankParm, 2 a template from bankParm.
    signed char parmCount;
    unsigned char unk05[3]; // Not read by the library.
    VoxMatchParm parms[1];
};

// In progress. The sentence's tables follow the phrase offsets, on a word boundary.
struct VoxSentence {
    unsigned char pickWeight; // How likely the sentence is to be tried first, packed as a scale and a count.
    unsigned char frequency; // The chance, out of 100, that the sentence is considered.
    unsigned char phraseCountAndRule; // The upper six bits count the phrases, the lower two hold the short rule.
    unsigned char storedParmCount;
    unsigned char contextCount;
    unsigned char unk05[3]; // Not read by the library.
    unsigned char phraseOffsets[1]; // In words from the start of the sentence.
};

// In progress. An event lists its sentences, then the rules and conditions that choose between them.
struct VoxEvent {
    unsigned short eventId;
    unsigned short lifetime; // Ticks the event may wait in the queue, or 0 for no limit.
    unsigned short priority;
    unsigned char sentenceCount;
    unsigned char ruleCount;
    unsigned char repeatControl; // The upper four bits count the contexts, the lower four limit repeats.
    signed char probability; // The chance, out of 100, that the event is queued.
    unsigned char flags;
    signed char parmCount;
    unsigned char tables[1]; // The sentence offsets come first, in words from the start of the event.
};

// The flag bits of a VoxEvent.
enum VoxEventFlags {
    VOXEVENT_FILTERED = 1,      // The channel's filter shortens this event's sentences.
    VOXEVENT_FILTER_QUEUE = 2,  // The channel's filter can drop this event from the queue.
    VOXEVENT_KEEP = 4,          // A newer choice does not clear this event.
    VOXEVENT_PARM_CHECK = 8,    // Each sentence states which parameters have to be set.
    VOXEVENT_FOLLOW_GROUP = 16, // The event lists the events that may follow it.
    VOXEVENT_PLAY_NOW = 32      // The event is played as soon as it is queued.
};

// One three-byte entry of an event's rule or context table, unpacked.
struct VoxRule {
    int id;
    int parm;
    int type;
};

// In progress. The loaded database header prefixes its variable tables.
struct VoxData {
    int version; // The upper half has to be SPCH_DATA_VERSION's.
    int interfaceOffset; // Where the Csis interface table starts, or 0 when there is none.
    unsigned char bankKey;
    unsigned char dataId;
    unsigned char unk0A; // Not read by the library.
    unsigned char registered; // Set once the events are subscribed through Csis.
    unsigned char unk0C[4]; // Not read by the library.
    unsigned short eventCount;
    unsigned char globalParmCount;
    unsigned char unk13; // Not read by the library.
    unsigned short filterLength; // The longest sentence, in phrases, that a filtered channel speaks.
    unsigned short filterPriority; // Events below this priority are dropped on a filtered channel.
    unsigned short eventOffsets[1]; // In words from the start of the data.
};

// A loaded database and the channel its events are spoken on.
struct EventDatInfo {
    VoxData* data;
    unsigned int channel;
};

// The event IDs that may follow the last choice on a channel.
struct SPCHType_FollowData {
    int count;
    unsigned short* events;
};

// Each channel remembers its previous event and how often it has repeated.
struct SPCHChannelHistory {
    EventSpec event;
    int repeats;
};

// One recent pick and the group that shares its history.
struct SPCHRandomPick {
    unsigned short value;
    unsigned short group;
};

// The samples still in the running for one phrase of a sentence.
struct PhrasePickInfo {
    int handle; // The bank's handle, or -1 when it isn't loaded.
    short bankIndex;
    short templateIndex; // -1 when the phrase doesn't use a template.
    unsigned char firstCandidate;
    unsigned char candidateCount;
    unsigned char choice; // The chosen entry of the sentence's candidate list.
    unsigned char done;
};

// The most phrases a sentence may have.
#define SPCH_MAX_PHRASES 12

// The candidate samples of every phrase of the sentence being tried, in one shared list.
struct SentencePickInfo {
    PhrasePickInfo phrases[SPCH_MAX_PHRASES];
    unsigned char phraseCount;
    unsigned char candidateCount;
    unsigned char candidates[256];
};

// The sample chosen for one phrase.
struct SPCHPhraseChoice {
    int handle;
    short bankIndex;
    short templateIndex;
    unsigned short sample;
};

// The sentence a channel plays next.
struct SPCHSentenceChoice {
    VoxEvent* event;
    VoxSentence* sentence;
    unsigned char sentenceIndex;
    unsigned char valid;
    unsigned char phraseCount;
    unsigned char unk0B; // Cleared with the rest and never read.
    unsigned int* parameters; // A copy of the event's selector and parameters.
    SPCHPhraseChoice phrases[SPCH_MAX_PHRASES];
};

// The most events that can wait at once, and the number of speech channels.
#define SPCH_QUEUE_SIZE 16
#define SPCH_CHANNELS 8

// An event waiting to be spoken.
struct SPCHQueuedEvent {
    unsigned int tick;
    unsigned short sequence; // Orders the events that were queued on the same tick.
    unsigned char active;
    unsigned char channel;
    VoxEvent* data;
    unsigned int* parameters; // The packed EventSpec, then the event's parameters.
};

// Channel counts and saved queue slots precede the pending events.
struct SPCHEventQueue {
    int counts[SPCH_CHANNELS];
    int lastSlots[SPCH_CHANNELS];
    SPCHQueuedEvent events[SPCH_QUEUE_SIZE];
};

// The packed encoding selector occupies one signed argument word.
enum CompressionType {
    COMPRESSION_NONE = 0,
    COMPRESSION_TEN_TO_ONE = 1,
    COMPRESSION_SEVEN_TO_TWO = 2
};

// The part of a sample bank the host has to play for one phrase.
struct SPCHType_SampleRequestData {
    int handle;
    unsigned int offset;
    unsigned int size;
    EventSpec event;
    unsigned int channel;
    unsigned int subBank;
    unsigned int dataId;
    int interrupt; // Set for the first phrase of an event with VOXEVENT_PLAY_NOW.
};

typedef int (*SPCHSampleRequestCallback)(SPCHType_SampleRequestData* request);
typedef int (*SPCHRuleTestCallback)(EventSpec* event, int rule, unsigned int value, unsigned int dataId);
typedef void (*SPCHRuleSetCallback)(EventSpec* event, int rule, unsigned int value, unsigned int dataId);
typedef int (*SPCHEventFilterCallback)(EventSpec* event);
typedef int (*SPCHRetryCallback)(int attempt, unsigned int* parameters);

// The calls the library makes back into the game while it chooses and plays speech.
struct SPCHCallbacks {
    SPCHSampleRequestCallback requestSample;
    SPCHRuleTestCallback testRule;
    SPCHRuleSetCallback setRule;
    SPCHEventFilterCallback filterEvent;
    SPCHRetryCallback retryEvent; // Can change an event's parameters when no sentence fits them.
};

// Services the game lends the library before it is initialized.
struct SPCHHostCallbacks {
    void (*abort)();
    int (*print)(const char* format, ...);
    int (*getTick)(int unused);
};

// The library's allocation and release hooks use the host heap.
typedef void* (*SPCHAllocateCallback)(unsigned int size);
typedef void (*SPCHReleaseCallback)(void* memory);
typedef int (*SPCHAddEventCallback)(int event, int parmCount, ...);

extern SPCHAllocateCallback gSpchAllocate;
extern SPCHReleaseCallback gSpchRelease;
extern SPCHHostCallbacks gSpchHost;
extern int gSpchInitialized;
extern SPCHBankEntry* gSpchBanks;
extern int gSpchNextBankHandle;
extern int gSpchBankCapacity;
extern int gSpchBankCount;
extern int gSpchUseCycles;
extern int gSpchAddingEvent;
extern int gSpchPlaying;
extern int gSpchPickWeightScales[8];
extern unsigned int gSpchRandomState[6];
extern int gSpchRandomHistoryHead;
extern char gSpchVersion[];
extern SPCHCallbacks gSpchCallbacks;
extern EventDatInfo gSpchEventDats[SPCH_CHANNELS];
extern SPCHEventQueue gSpchQueue;
extern SPCHChannelHistory gSpchHistory[SPCH_CHANNELS];
extern unsigned int gSpchCycle;
extern int gSpchBytesPerSecond;
extern int gSpchChannelFilters[SPCH_CHANNELS];
extern unsigned int gSpchQueueLookahead;
extern unsigned int gSpchLastEventTick;
extern unsigned short gSpchLastEventSequence;
extern SPCHSentenceChoice gSpchChoices[SPCH_CHANNELS];
extern SPCHRandomPick gSpchRandomHistory[32];

// Returns the stored match values of a database, which follow its event offsets.
inline unsigned char* iSPCH_GetGlobalMatchParms(VoxData* data) {
    int size = 2 * data->eventCount;
    size = SPCH_ALIGN4(size);
    return (unsigned char*)data->eventOffsets + size;
}

// Reads a table of offsets in words and returns one of them in bytes.
inline int iSPCH_GetTableOffset(unsigned short* offsets, int index) {
    return offsets[index] * 4;
}

// Returns one of the event's sentences.
inline VoxSentence* iSPCH_GetSentence(VoxEvent* event, int index) {
    return (VoxSentence*)((char*)event + iSPCH_GetTableOffset((unsigned short*)event->tables, index));
}

// Returns the event's rules, which follow its sentence offsets.
inline unsigned char* iSPCH_GetEventRules(VoxEvent* event) {
    int size = 2 * event->sentenceCount;
    size = SPCH_ALIGN4(size);
    return event->tables + size;
}

// Returns the size of the two sets of rule bits that every sentence of an event has.
inline int iSPCH_GetSentenceRuleSize(unsigned short ruleCount, int sentenceCount) {
    return SPCH_ALIGN4(2 * ((ruleCount + 7) / 8 * sentenceCount));
}

// Returns the rule bits each sentence asks for, then the bits it tests, which follow the rules.
inline unsigned char* iSPCH_GetSentenceRules(VoxEvent* event) {
    unsigned char* table = iSPCH_GetEventRules(event);
    int size = 3 * event->ruleCount;
    size = SPCH_ALIGN4(size);
    return table + size;
}

// Returns the event's contexts, which follow the sentences' rule bits.
inline unsigned char* iSPCH_GetEventContexts(VoxEvent* event) {
    unsigned char* table = iSPCH_GetSentenceRules(event);
    table += iSPCH_GetSentenceRuleSize(event->ruleCount, event->sentenceCount);
    return table;
}

// Returns the parameter checks of an event with VOXEVENT_PARM_CHECK, which follow the contexts: two
// bits per parameter that state its check, then the parameters each sentence wants to have passed.
inline unsigned char* iSPCH_GetParmChecks(VoxEvent* event) {
    return iSPCH_GetEventContexts(event) + SPCH_ALIGN4(3 * (event->repeatControl >> 4));
}

// Returns the parameters, one bit each, that have to pass their check for a sentence.
inline unsigned short iSPCH_GetRequiredParms(VoxEvent* event, int sentence) {
    unsigned short* required = (unsigned short*)(iSPCH_GetParmChecks(event) + 4);
    return required[sentence];
}

// Returns the values each context may have for the sentence, which follow its phrase offsets.
inline unsigned int* iSPCH_GetContextMasks(VoxSentence* sentence) {
    return (unsigned int*)(sentence->phraseOffsets + SPCH_ALIGN4(sentence->phraseCountAndRule >> 2));
}

// Returns the values stored while the sentence is put together, which follow its context masks.
inline unsigned int* iSPCH_GetStoredParms(VoxSentence* sentence) {
    return iSPCH_GetContextMasks(sentence) + sentence->contextCount;
}

// Reads a sentence's table of phrase offsets in words and returns one of them in bytes.
inline int iSPCH_GetPhraseOffset(unsigned char* offsets, int index) {
    return offsets[index] * 4;
}

// Returns one of the sentence's phrases.
inline VoxPhrase* iSPCH_GetPhrase(VoxSentence* sentence, int index) {
    return (VoxPhrase*)((char*)sentence + iSPCH_GetPhraseOffset(sentence->phraseOffsets, index));
}

// Returns one of the phrase's match parameters.
inline VoxMatchParm* iSPCH_GetMatchParm(VoxPhrase* phrase, int index) {
    VoxMatchParm* parms = phrase->parms;
    return &parms[index];
}

// Returns the list of following events, the last table of an event with VOXEVENT_FOLLOW_GROUP.
inline unsigned char* iSPCH_GetFollowGroup(VoxEvent* event) {
    unsigned char* table = iSPCH_GetEventContexts(event);
    table += SPCH_ALIGN4(3 * (event->repeatControl >> 4));
    if (event->flags & VOXEVENT_PARM_CHECK) {
        table += SPCH_ALIGN4(4 + 2 * event->sentenceCount);
    }
    return table;
}

// Marks a channel as having nothing to say.
inline void iSPCH_ResetSentenceChoice(unsigned int channel) {
    gSpchChoices[channel].event = 0;
    gSpchChoices[channel].sentence = 0;
    gSpchChoices[channel].sentenceIndex = 0;
    gSpchChoices[channel].valid = 0;
    gSpchChoices[channel].phraseCount = 0;
    gSpchChoices[channel].unk0B = 0;
    gSpchChoices[channel].parameters = 0;
    for (int i = 0; i < SPCH_MAX_PHRASES; i++) {
        gSpchChoices[channel].phrases[i].handle = -1;
        gSpchChoices[channel].phrases[i].bankIndex = -1;
        gSpchChoices[channel].phrases[i].templateIndex = -1;
        gSpchChoices[channel].phrases[i].sample = 0;
    }
}

extern SPCHAddEventCallback SPCH_AddEvent;

int SPCHEXT_gettick(void);
void* iSPCH_MemAlloc(unsigned int size);
void iSPCH_MemFree(void* memory);

void iSPCH_InitBankTable(void);
void iSPCH_ResetBankTable(void);
short iSPCH_FindBank(unsigned short bank, int& handle);
short iSPCH_FindSubBank(unsigned short bank, unsigned short subBank, int& handle);
int iSPCH_TestSubBankBounds(int bank, unsigned int sample);
int iSPCH_FindBankIndexFromHandle(int handle);
void iSPCHBank_AddToQueue(VOXBANKHDR* header, int sample);
int iSPCHBank_GetSampleTimeInQueue(VOXBANKHDR* header, int sample);
void iSPCH_ClearCycleBits(VOXBANKHDR* header);
unsigned int iSPCH_CycleBoundary(unsigned int group, int sampleCount, int groupCount);
void iSPCH_SetCycleBits(VOXBANKHDR* header);
void SPCH_SetCycle(unsigned int cycle);
unsigned int SPCH_GetBankMemorySize(unsigned int count);
void SPCH_InitBankMem(int count, char* memory);
void SPCH_RemoveBank(int handle);
int SPCH_AddBank(char* data);
unsigned char* iSPCH_GetSampleParmAddr(VOXBANKHDR* header, int sample);
int iSPCH_GetSampleSizeData(VOXBANKHDR* header, int sample, unsigned int* offset, unsigned int* size);

unsigned int iSPCH_PackEventSpec(unsigned char bankKey, unsigned char dataId, unsigned short event);
VoxEvent* iSPCH_SearchEventDat(VoxData* data, int event);
int iSPCH_FindEventDatInfo(EventSpec* event, EventDatInfo** info);
VoxEvent* iSPCH_FindEvent(EventSpec* event);
int iSPCH_FindEventChannel(EventSpec* event, unsigned int* channel);
int iSPCH_GetDatID(EventSpec* event, unsigned int* dataId);
int iSPCH_GetGlobalMatchParmsArray(EventSpec* event, unsigned char** parameters);
void iSPCH_InitEventDat(void);
int iSPCH_GetFilterLength(EventSpec* event);
void iSPCH_InitEventQueue(void);
int iSPCH_FindEventSlot(unsigned int priority, unsigned int channel);
int iSPCH_HasLastEvent(unsigned int channel);
void iSPCH_InitFollowData(SPCHType_FollowData* followData);
int iSPCH_EventInFollowGroup(unsigned short event, SPCHType_FollowData* followData);
int iSPCH_ChooseEventSearch(SPCHType_FollowData* followData, unsigned int channel);
int iSPCH_ChooseEvent(unsigned int channel);
int iSPCH_GetQueuedEventCount(unsigned int channel);
void iSPCH_ClearOldEvents(int slot);
int iSPCH_AllowEvent(EventSpec* event);
int SPCH_Play(unsigned int channel);
int iSPCH_AddEvent(unsigned int* parameters);
int SPCH_AddEventV(int event, int parmCount, ...);
void SPCH_ClearEventQueue(void);
void iSPCH_ClearEvent(int slot);
void SPCH_PlayLastEvent(unsigned int channel);
int SPCH_Choose(unsigned int channel);

void SPCH_SetMemoryCallbacks(SPCHAllocateCallback allocate, SPCHReleaseCallback release);
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType compression);
SPCHHostCallbacks* SPCH_GetHostCallbacks(void);
int SPCH_AddEventDB(char* data, unsigned int channel);

void SPCH_SetRuleCallbacks(SPCHRuleTestCallback testRule, SPCHRuleSetCallback setRule);
void SPCH_SetEventFilter(SPCHEventFilterCallback filter);
void SPCH_Shutdown(void);
void iSPCH_ClearCallbacks(void);
int SPCH_Init(SPCHSampleRequestCallback requestSample, unsigned int seed, int bytesPerSecond);
void iSPCH_InitInGame(void);
void iSPCH_GetDataKeys(VoxData* data, unsigned int* bankKey, unsigned int* dataId);
int iSPCH_RepeatEvent(VoxEvent* event, unsigned int channel);
void iSPCH_RandomizeSentences(VoxEvent* event, unsigned char* order);
void iSPCH_InitSentencePicks(SentencePickInfo* picks);
int iSPCH_SentenceGetChoices(SentencePickInfo* picks, VoxSentence* sentence, unsigned int* parameters, int status);
int iSPCH_SentenceMakeChoice(EventSpec* event, SentencePickInfo* picks, VoxSentence* sentence, int status,
                             int maxLength);
void iSPCH_ConstantRuleSet(EventSpec* spec, VoxEvent* event, VoxSentence* sentence);
int iSPCH_MakeSampleRequests(VoxEvent* event, VoxSentence* sentence, EventSpec* spec);

int iSPCH_TestValidParm(unsigned int value, unsigned int mask, int parm);
int iSPCH_CheckFrequency(VoxSentence* sentence);
void iSPCH_ClearSentenceChoiceChannel(unsigned int channel);
void iSPCH_InitSentenceChoice(void);
void iSPCH_SaveChosenSentence(SentencePickInfo* picks, unsigned int channel, VoxEvent* event,
                              VoxSentence* sentence, int sentenceIndex, unsigned int* parameters);
int iSPCH_HasChosenSentence(unsigned int channel);
int iSPCH_PlayChosen(unsigned int channel);
int iSPCH_SentenceIsContextMatch(VoxEvent* event, VoxSentence* sentence, unsigned int* parameters);
int iSPCH_ChooseSentence(unsigned int* parameters);
int iSPCH_ChooseSingleSentence(int slot);

void SPCH_SetQueueLookahead(unsigned int ticks);
void iSPCH_EACseedrandom(unsigned int seed);
unsigned int iSPCH_EACrandom(void);
void iSPCH_AddRandToQueue(unsigned short value, unsigned short group);
int iSPCH_FindRandInQueue(unsigned short value, int historyLength, unsigned short group);
void iSPCH_InitRandom(unsigned int seed);
int iSPCH_Rand(int range, int group);

void SPCH_ClearMatchParmSettings(unsigned long channel);
int iSPCH_BindData(char* data, unsigned int channel);
void iSPCH_InitCsis(void* data);

int iSPCH_SentenceUsesParm(VoxSentence* sentence, int parm);
int iSPCH_GetRuleID(VoxEvent* event, int index);
void iSPCH_RuleSet(EventSpec* spec, VoxEvent* event, int sentence, unsigned int* parameters);
unsigned int iSPCH_GetRuleSettings(EventSpec* spec, VoxEvent* event, unsigned int* parameters, unsigned int* unknown);
void iSPCH_GetSentenceRuleSettings(VoxEvent* event, int sentence, unsigned int* values, unsigned int* mask);
int iSPCH_CheckSentenceRules(VoxEvent* event, int sentence, unsigned int rules, unsigned int mask);

#endif

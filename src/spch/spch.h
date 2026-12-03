#ifndef SPCH_H
#define SPCH_H

/* In progress. The packed database selector supplies an event number and two bank keys. */
typedef struct EventSpec {
    unsigned short event;
    unsigned char dataId;
    unsigned char bankKey;
} EventSpec;

/* In progress. The loaded database header prefixes its variable tables. */
typedef struct VoxData {
    unsigned char unk00[8]; /* The fields before the bank keys are unresolved. */
    unsigned char bankKey;
    unsigned char dataId;
    unsigned char unk0A[6]; /* The fields between the keys and event count are unresolved. */
    unsigned short eventCount;
    unsigned char unk12[2]; /* The field before the filter length is unresolved. */
    unsigned short filterLength;
    unsigned char unk16[2]; /* The field before the offset table is unresolved. */
    unsigned short eventOffsets[1];
} VoxData;

/* The channel word is saved alongside each loaded speech database. */
typedef struct EventDatInfo {
    VoxData *data;
    unsigned int channel;
} EventDatInfo;

/* In progress. Counts in the packed header locate the variable rule tables. */
typedef struct VoxEvent {
    unsigned short eventId;
    unsigned char unk02[4]; /* The fields between the event ID and sentence count are unresolved. */
    unsigned char sentenceCount;
    unsigned char ruleCount;
    unsigned char repeatControl;
    unsigned char unk09; /* The byte before the flags is unresolved here. */
    unsigned char flags;
    unsigned char unk0B; /* The field before the variable tables is unresolved here. */
    unsigned char tables[1];
} VoxEvent;

/* In progress. The sentence prefix controls whether it can enter the choice set. */
typedef struct VoxSentence {
    unsigned char unk00; /* The first byte's role is unresolved here. */
    unsigned char frequency;
    unsigned char phraseCountAndRule;
} VoxSentence;

/* The event IDs that may follow the last choice on a channel. */
typedef struct SPCHType_FollowData {
    int count;
    unsigned short *events;
} SPCHType_FollowData;

/* Each channel remembers its previous event and how often it has repeated. */
typedef struct SPCHChannelHistory {
    EventSpec event;
    unsigned int repeats;
} SPCHChannelHistory;

/* One recent pick and the group that shares its history. */
typedef struct SPCHRandomPick {
    unsigned short value;
    unsigned short group;
} SPCHRandomPick;

/* In progress. The choice exposes only its validity flag here. */
typedef struct SPCHSentenceChoice {
    unsigned char unk00[9]; /* The fields before the validity flag are unresolved. */
    unsigned char valid;
    unsigned char unk0A[0x96]; /* The remaining sentence choice fields are unresolved. */
} SPCHSentenceChoice;

/* Each slot holds an event, its queue timestamp and packed parameters. */
typedef struct SPCHQueuedEvent {
    unsigned int tick;
    unsigned short sequence;
    unsigned char active;
    unsigned char channel;
    VoxEvent *data;
    EventSpec *parameters;
} SPCHQueuedEvent;

/* Channel counts and saved queue slots precede the pending events. */
typedef struct SPCHEventQueue {
    int counts[8];
    int lastSlots[8];
    SPCHQueuedEvent events[16];
} SPCHEventQueue;

extern EventDatInfo lbl_8069B7CC[8];
extern SPCHChannelHistory lbl_8069B94C[8];
extern int lbl_80624450;
extern SPCHRandomPick lbl_8069BEC0[32];
extern SPCHSentenceChoice lbl_8069B9C0[8];
extern SPCHEventQueue lbl_8069B80C;
extern int (*lbl_8069B7C4)(EventSpec *event);
extern int lbl_80624414;

int iSPCH_Rand(int range, int group);
int iSPCH_HasChosenSentence(unsigned int channel);
int iSPCH_PlayChosen(unsigned int channel);
void iSPCH_ClearSentenceChoiceChannel(unsigned int channel);
int iSPCH_ChooseSingleSentence(int slot);

/* The library's optional allocation and release hooks use the host heap. */
typedef void *(*SPCHAllocateCallback)(unsigned int size);
typedef void (*SPCHReleaseCallback)(void *memory);

extern SPCHAllocateCallback lbl_806243E0;
extern SPCHReleaseCallback lbl_806243E4;
extern int lbl_806243F4;
extern int lbl_80624418[8];
extern unsigned int lbl_80624438[6];
extern int lbl_8069B990;
extern unsigned int lbl_8069B9B4;

void *iSPCH_MemAlloc(unsigned int size);
void iSPCH_MemFree(void *memory);
void iSPCH_EACseedrandom(unsigned int seed);
void iSPCH_ResetBankTable(void);
void iSPCH_InitEventDat(void);

/* The packed encoding selector occupies one signed argument word. */
typedef int CompressionType;

#endif

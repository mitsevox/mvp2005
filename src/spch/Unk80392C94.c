#include "spch.h"
#include "spchsamp.h"
#include <stddef.h>

/* In progress. The sample range and random group drive one phrase draw. */
typedef struct PhrasePickInfo {
    unsigned char unk00[4]; /* Other phrase selection fields precede the random group. */
    short randomGroup;
    unsigned char unk06[2]; /* The field between the group and sample range is unresolved here. */
    unsigned char firstSample;
    unsigned char sampleCount;
    unsigned char selectedSample;
} PhrasePickInfo;

/* In progress. This prefix reaches the byte table of candidate sample indexes. */
typedef struct SentencePickInfo {
    unsigned char unk00[0x91]; /* The preceding phrase records and count are unresolved here. */
    unsigned char candidateCount;
    unsigned char candidates[255];
} SentencePickInfo;

typedef int (*SPCHRuleTestCallback)(EventSpec *, int, unsigned int, unsigned int);
typedef void (*SPCHRuleSetCallback)(EventSpec *, int, unsigned int, unsigned int);

/* In progress. The speech callback table starts with the sample request hook. */
typedef struct SPCHRuleCallbacks {
    unsigned char unk00[4]; /* This prefix does not use the sample request hook. */
    SPCHRuleTestCallback testRule;
    SPCHRuleSetCallback setRule;
} SPCHRuleCallbacks;

extern SPCHRuleCallbacks lbl_8069B7B8;

void fn_80392CC0(void);

/* Install the rule callbacks only while the speech library is initialized. */
void SPCH_SetRuleCallbacks(SPCHRuleTestCallback testRule, SPCHRuleSetCallback setRule) {
    if (lbl_806243F4 == 0x1789A34) {
        lbl_8069B7B8.testRule = testRule;
        lbl_8069B7B8.setRule = setRule;
    }
}

/* A filter can be installed once the speech library has been initialized. */
void SPCH_SetEventFilter(int (*filter)(EventSpec *)) {
    if (lbl_806243F4 == 0x1789A34) {
        lbl_8069B7C4 = filter;
    }
}

/* Remove the installed callbacks and forget loaded speech banks and event databases. */
void SPCH_Shutdown(void) {
    if (lbl_806243F4 == 0x1789A34) {
        lbl_806243F4 = 0;
        fn_80392CC0();
        iSPCH_ResetBankTable();
        iSPCH_InitEventDat();
    }
}

/* Expose the keys from the packed database header as two caller words. */
void iSPCH_GetDataKeys(VoxData *data, unsigned int *bankKey, unsigned int *dataId) {
    *bankKey = data->bankKey;
    *dataId = data->dataId;
}

/* Mark a selected sample as used for the bank's current cycle. */
void iSPCH_ClearCycleBit(VOXBANKHDR *header, int sample) {
    int byteIndex = sample / 8 + 1;
    int fieldCount = header->parameterWidth & 0x7F;
    int recordBytes = header->sampleCount * (fieldCount + 2);
    unsigned char *cycles = (unsigned char *)header
        + ((offsetof(VOXBANKHDR, records) + recordBytes + 3) & ~3)
        + 4 * fieldCount;
    unsigned char mask = ~(1 << (sample % 8));
    cycles[byteIndex] &= mask;
}

/* Return the bit mask when the sample flag is set. */
int iSPCH_TestBit(unsigned char *bits, int index) {
    unsigned char mask = 1 << (index % 8);
    return bits[index / 8] & mask;
}

/* Preserve existing candidate indexes when the byte count is full. */
int iSPCH_AppendSampleCandidate(SentencePickInfo *picks, unsigned char sample) {
    int added = 0;
    if (picks->candidateCount < 255) {
        picks->candidates[picks->candidateCount] = sample;
        picks->candidateCount++;
        added = 1;
    }
    return added;
}

/* Convert encoded sample bytes to hundredths of a second. */
int iSPCH_BytesToCentiseconds(int bytes) {
    int time = 0;
    if (lbl_8069B990 != 0) {
        time = bytes * 100 / lbl_8069B990;
    }
    return time;
}

/* Expand the five-bit weight with the scale selected by its upper three bits. */
int iSPCH_ExpandPickWeight(unsigned int weight) {
    return (weight & 31) * lbl_80624418[(weight >> 5) & 7];
}

/* Choose a sample within the phrase's range using its random history group. */
int iSPCH_PickPhraseSample(PhrasePickInfo *pick) {
    pick->selectedSample = pick->firstSample + iSPCH_Rand(pick->sampleCount, pick->randomGroup);
    return 1;
}

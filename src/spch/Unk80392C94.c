#include "spch.h"
#include "spchsamp.h"
#include <stddef.h>

/* In progress. The sample range and random group drive one phrase draw. */
typedef struct PhrasePickInfo {
    unsigned char unk00[4]; /* Other phrase selection fields precede the random group. */
    short randomGroup;
    short templateIndex;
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

/* In progress. This prefix exposes the two speech rule callbacks. */
typedef struct SPCHRuleCallbacks {
    unsigned char unk00[4]; /* The preceding callback slot is unresolved here. */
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

/* Test the sample's bit in the phrase's template after the optional bank tables. */
int iSPCH_CheckTemplateSample(PhrasePickInfo *pick, VOXBANKHDR *header, int sample) {
    int result = 0;
    int templateIndex = pick->templateIndex;
    if (header->sampleBound > templateIndex) {
        int fieldCount = header->parameterWidth & 0x7F;
        int sampleCount = header->sampleCount;
        int recordBytes = sampleCount * (fieldCount + 2);
        int bitIndex = sample + sampleCount * templateIndex;
        unsigned char *bits = (unsigned char *)header
            + ((offsetof(VOXBANKHDR, records) + recordBytes + 3) & ~3)
            + 4 * fieldCount;
        int cycleBytes = 0;
        if (header->parameterWidth & 0x80) {
            cycleBytes = (sampleCount + 7) / 8 + 1;
        }
        bits += cycleBytes;
        if (header->queueLength) {
            bits += header->queueLength + 1;
        }
        result = iSPCH_TestBit(bits, bitIndex);
    }
    return result;
}

/* Require any selected template and cycle to allow the sample. */
int iSPCH_SampleExists(PhrasePickInfo *pick, VOXBANKHDR *header, int sample) {
    int exists = 1;
    if (sample > header->sampleCount) {
        exists = 0;
    } else if (pick->templateIndex == -1 || (exists = iSPCH_CheckTemplateSample(pick, header, sample)) != 0) {
        if (header->parameterWidth & 0x80) {
            int fieldCount = header->parameterWidth & 0x7F;
            int recordBytes = header->sampleCount * (fieldCount + 2);
            unsigned char *bits = (unsigned char *)header
                + ((offsetof(VOXBANKHDR, records) + recordBytes + 3) & ~3)
                + 4 * fieldCount + 1;
            exists = iSPCH_TestBit(bits, sample);
        }
    }
    return exists;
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

/* A zero repeat limit lets the same event continue without a cap. */
int iSPCH_RepeatEvent(VoxEvent *event, unsigned int channel) {
    int repeat = 1;
    if (event->eventId == lbl_8069B94C[channel].event.event) {
        int repeatLimit = event->repeatControl & 15;
        if (repeatLimit > 0) {
            repeat = (int)lbl_8069B94C[channel].repeats < repeatLimit;
        }
    }
    return repeat;
}

/* Apply the packed short rule before drawing from the sentence's phrases. */
int iSPCH_ShortRuleStatus(VoxSentence *sentence, int status) {
    int rule = sentence->phraseCountAndRule & 3;
    int allowed = 0;
    if (rule == 1 && status == 2)
        allowed = 1;
    else if (rule == 2 && status != 2)
        allowed = 1;
    else if (rule == 0)
        allowed = 1;
    return allowed;
}

/* Choose a sample within the phrase's range using its random history group. */
int iSPCH_PickPhraseSample(PhrasePickInfo *pick) {
    pick->selectedSample = pick->firstSample + iSPCH_Rand(pick->sampleCount, pick->randomGroup);
    return 1;
}

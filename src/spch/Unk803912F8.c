#include "spchsamp.h"
#include "spch.h"
#include <stddef.h>
#include <string.h>

/* Begin speech initialization with an empty bank table and handle sequence. */
void iSPCH_InitBankTable(void) {
    lbl_806243F8 = 0;
    lbl_80624400 = 0;
    lbl_80624404 = 0;
    lbl_806243FC = 0;
}

/* Discard the bank table and its handle sequence when speech shuts down. */
void iSPCH_ResetBankTable(void) {
    lbl_806243F8 = 0;
    lbl_80624400 = 0;
    lbl_80624404 = 0;
    lbl_806243FC = 0;
}

/* Returns the workspace size for one handle and bank header pointer per bank. */
unsigned int SPCH_GetBankMemorySize(unsigned int count) {
    return count * sizeof(SPCHBankEntry);
}

/* Look up the bank ID without requiring a subbank match. */
short iSPCH_FindBank(unsigned short bank, int *handle) {
    int first = 0;
    int last = lbl_80624404 - 1;
    if (lbl_806243F8 != 0 && lbl_80624404 != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            unsigned short entryBank = lbl_806243F8[middle].header->bank;
            if (bank == entryBank) {
                *handle = lbl_806243F8[middle].handle;
                return middle;
            }
            if (bank > entryBank) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
    }
    return -1;
}

/* Find the exact bank and subbank pair in the sorted table. */
short iSPCH_FindSubBank(unsigned short bank, unsigned short subBank, int *handle) {
    int first = 0;
    int last = lbl_80624404 - 1;
    if (lbl_806243F8 != 0 && lbl_80624404 != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            VOXBANKHDR *header = lbl_806243F8[middle].header;
            if (bank == header->bank && subBank == header->subBank) {
                *handle = lbl_806243F8[middle].handle;
                return middle;
            }
            if (bank > lbl_806243F8[middle].header->bank ||
                (bank == lbl_806243F8[middle].header->bank && subBank > lbl_806243F8[middle].header->subBank)) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
    }
    return -1;
}

/* A sample is in bounds only when its subbank supplies a numeric limit. */
int iSPCH_TestSubBankBounds(int bank, unsigned int sample) {
    int inBounds = 0;
    if (lbl_806243F8 != 0 && bank >= 0) {
        unsigned short bound = lbl_806243F8[bank].header->sampleBound;
        if (bound != 0xFFFF) {
            inBounds = sample < bound;
        }
    }
    return inBounds;
}

/* Keep the most recent samples in the bank's bounded history queue. */
void iSPCHBank_AddToQueue(VOXBANKHDR *header, int sample) {
    if (header->queueLength) {
        int fieldCount = header->parameterWidth & 0x7F;
        int sampleCount = header->sampleCount;
        int recordBytes = sampleCount * (fieldCount + 2);
        unsigned char *queue = (unsigned char *)header
            + ((offsetof(VOXBANKHDR, records) + recordBytes + 3) & ~3)
            + 4 * fieldCount;
        int skip = 0;
        unsigned char position;
        unsigned char *entries;
        if (header->parameterWidth & 0x80) {
            skip = (sampleCount + 7) / 8 + 1;
        }
        position = queue[skip];
        entries = queue + skip;
        if (position < header->queueLength) {
            entries[position + 1] = sample;
        }
        position++;
        if (position >= header->queueLength) {
            position = 0;
        }
        queue[skip] = position;
    }
}

/* Clear sample eligibility while preserving the cycle-group count. */
void iSPCH_ClearCycleBits(VOXBANKHDR *header) {
    int fieldCount = header->parameterWidth & 0x7F;
    int sampleCount = header->sampleCount;
    int recordBytes = sampleCount * (fieldCount + 2);
    unsigned char *cycles = (unsigned char *)header
        + ((offsetof(VOXBANKHDR, records) + recordBytes + 3) & ~3)
        + 4 * fieldCount;
    if (cycles[0]) {
        int byteCount = (sampleCount + 7) / 8;
        int index;
        for (index = 1; index <= byteCount; index++) {
            cycles[index] = 0;
        }
    }
}

/* Divide the samples into groups, giving the first groups any extra samples. */
unsigned int iSPCH_CycleBoundary(unsigned int group, int sampleCount, int groupCount) {
    int groupSize = sampleCount / groupCount;
    unsigned int remainder = sampleCount % groupCount;
    unsigned int boundary;
    if (group > remainder)
        boundary = groupSize * group + remainder;
    else
        boundary = groupSize * group + group;
    return boundary;
}

/* Pack the event and its database keys for the word-sized dispatch interface. */
unsigned int iSPCH_PackEventSpec(unsigned char bankKey, unsigned char dataId, unsigned short event) {
    EventSpec spec;
    unsigned int packed;
    spec.dataId = dataId;
    spec.event = event;
    spec.bankKey = bankKey;
    memcpy(&packed, &spec, sizeof packed);
    return packed;
}

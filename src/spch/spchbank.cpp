// The banks of speech samples the game has loaded, and which of their samples may be picked.
#include "spch.h"

#include <stddef.h>
#include <string.h>

// Starts with no banks loaded.
void iSPCH_InitBankTable(void) {
    gVoxBanks = 0;
    gNumBanks = 0;
    gBankCount = 0;
    gUniqueBankHandle = 0;
}

// Forgets the bank table when the library shuts down.
void iSPCH_ResetBankTable(void) {
    gVoxBanks = 0;
    gNumBanks = 0;
    gBankCount = 0;
    gUniqueBankHandle = 0;
}

// Starts a new cycle: every bank that takes turns makes only this cycle's group of samples available.
void SPCH_SetCycle(unsigned int cycle) {
    if (gSPCH_Initialized) {
        gGameNum = cycle;
        if (gVoxBanks) {
            for (int i = 0; i < gNumBanks; i++) {
                VOXBANKHDR* header = gVoxBanks[i].header;
                if (header && (header->parameterWidth & 0x80)) {
                    iSPCH_ClearCycleBits(header);
                    iSPCH_SetCycleBits(header);
                }
            }
        }
    }
}

// Returns the workspace size for one handle and bank header pointer per bank.
unsigned int SPCH_GetBankMemorySize(unsigned int count) {
    return count * sizeof(SPCHBankEntry);
}

// Takes the host's memory for the bank table and empties every entry.
void SPCH_InitBankMem(int count, char* memory) {
    gNumBanks = count;
    gVoxBanks = (SPCHBankEntry*)memory;
    if (memory) {
        for (int i = 0; i < count; i++) {
            gVoxBanks[i].handle = 0;
            gVoxBanks[i].header = 0;
        }
    }
}

// Finds where a bank belongs in the table, which is sorted by bank and subbank. A bank that is
// already loaded has no place.
short iSPCH_FindInsertPosition(VOXBANKHDR* header) {
    int first = 0;
    int last = gBankCount - 1;
    if (gBankCount == 0) {
        return 0;
    }
    while (first <= last) {
        int middle = (first + last) / 2;
        if (header->bank == gVoxBanks[middle].header->bank && header->subBank == gVoxBanks[middle].header->subBank) {
            break;
        }
        if ((middle == 0 &&
             ((header->bank == gVoxBanks[0].header->bank && header->subBank < gVoxBanks[0].header->subBank) ||
              header->bank < gVoxBanks[0].header->bank)) ||
            (((header->bank == gVoxBanks[middle].header->bank && header->subBank < gVoxBanks[middle].header->subBank) ||
              header->bank < gVoxBanks[middle].header->bank) &&
             ((header->bank == gVoxBanks[middle - 1].header->bank &&
               header->subBank > gVoxBanks[middle - 1].header->subBank) ||
              header->bank > gVoxBanks[middle - 1].header->bank))) {
            return middle;
        }
        if (header->bank > gVoxBanks[middle].header->bank ||
            (header->bank == gVoxBanks[middle].header->bank && header->subBank > gVoxBanks[middle].header->subBank)) {
            first = middle + 1;
            if (gVoxBanks[first].header == 0) {
                return first;
            }
        } else {
            last = middle - 1;
        }
    }
    return -1;
}

// Finds a loaded bank by its number, whatever its subbank. Returns its place in the table, or -1.
short iSPCH_FindBank(unsigned short bank, int& handle) {
    int first = 0;
    int last = gBankCount - 1;
    if (gVoxBanks != 0 && gBankCount != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            unsigned short entryBank = gVoxBanks[middle].header->bank;
            if (bank == entryBank) {
                handle = gVoxBanks[middle].handle;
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

// Finds a loaded bank by its number and subbank. Returns its place in the table, or -1.
short iSPCH_FindSubBank(unsigned short bank, unsigned short subBank, int& handle) {
    int first = 0;
    int last = gBankCount - 1;
    if (gVoxBanks != 0 && gBankCount != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            VOXBANKHDR* header = gVoxBanks[middle].header;
            if (bank == header->bank && subBank == header->subBank) {
                handle = gVoxBanks[middle].handle;
                return middle;
            }
            if (bank > gVoxBanks[middle].header->bank ||
                (bank == gVoxBanks[middle].header->bank && subBank > gVoxBanks[middle].header->subBank)) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
    }
    return -1;
}

// Tells whether a number selects one of the bank's templates.
int iSPCH_TestSubBankBounds(int bank, unsigned int sample) {
    int inBounds = 0;
    if (gVoxBanks != 0 && bank >= 0) {
        unsigned short bound = gVoxBanks[bank].header->sampleBound;
        if (bound != 0xFFFF) {
            inBounds = sample < bound;
        }
    }
    return inBounds;
}

// Turns a bank's handle back into its place in the table.
int iSPCH_FindBankIndexFromHandle(int handle) {
    for (int i = 0; i < gBankCount; i++) {
        if (gVoxBanks[i].handle == handle) {
            return i;
        }
    }
    return -1;
}

// Forgets a bank before its memory is released, closing the gap it leaves in the table.
void SPCH_RemoveBank(int handle) {
    if (gVoxBanks) {
        int index = iSPCH_FindBankIndexFromHandle(handle);
        if (index >= 0) {
            for (; index < gBankCount; index++) {
                if (index == gBankCount - 1) {
                    gVoxBanks[index].handle = 0;
                    gVoxBanks[index].header = 0;
                } else {
                    gVoxBanks[index].handle = gVoxBanks[index + 1].handle;
                }
                gVoxBanks[index].header = gVoxBanks[index + 1].header;
            }
            gBankCount--;
        }
    }
}

// Remembers a sample among the bank's latest picks, so that it is not picked again too soon.
void iSPCHBank_AddToQueue(VOXBANKHDR* header, int sample) {
    if (header->queueLength) {
        int fieldCount = header->parameterWidth & 0x7F;
        int sampleCount = header->sampleCount;
        int recordBytes = sampleCount * (fieldCount + 2);
        unsigned char* queue = (unsigned char*)header
            + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
            + 4 * fieldCount;
        int skip = 0;
        unsigned char position;
        unsigned char* entries;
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

// Tells how many picks ago a sample was last spoken, or 0 when the queue has forgotten it.
int iSPCHBank_GetSampleTimeInQueue(VOXBANKHDR* header, int sample) {
    int time = 0;
    int queueLength = header->queueLength;
    if (queueLength > 0) {
        int fieldCount = header->parameterWidth & 0x7F;
        int sampleCount = header->sampleCount;
        int recordBytes = sampleCount * (fieldCount + 2);
        unsigned char* queue = (unsigned char*)header
            + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
            + 4 * fieldCount;
        int skip = 0;
        int position;
        unsigned char* entries;
        int i;
        if (header->parameterWidth & 0x80) {
            skip = (sampleCount + 7) / 8 + 1;
        }
        entries = queue + skip;
        position = queue[skip];
        entries++;
        i = 0;
        if (i < queueLength) {
            do {
                if (--position < 0) {
                    position = queueLength - 1;
                }
                if (entries[position] == sample) {
                    time = i + 1;
                    break;
                }
            } while (++i < queueLength);
        }
    }
    return time;
}

// Makes no sample of the bank available until the next cycle's group is set.
void iSPCH_ClearCycleBits(VOXBANKHDR* header) {
    int fieldCount = header->parameterWidth & 0x7F;
    int sampleCount = header->sampleCount;
    int recordBytes = sampleCount * (fieldCount + 2);
    unsigned char* cycles = (unsigned char*)header
        + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
        + 4 * fieldCount;
    if (cycles[0]) {
        int byteCount = (sampleCount + 7) / 8;
        int index;
        for (index = 1; index <= byteCount; index++) {
            cycles[index] = 0;
        }
    }
}

// Returns the first sample of a cycle group. The first groups get one sample more when the samples
// do not divide evenly.
unsigned int iSPCH_CycleBoundary(unsigned int group, int sampleCount, int groupCount) {
    int groupSize = sampleCount / groupCount;
    unsigned int remainder = sampleCount % groupCount;
    unsigned int boundary;
    if (group > remainder) {
        boundary = groupSize * group + remainder;
    } else {
        boundary = groupSize * group + group;
    }
    return boundary;
}

// Makes the current cycle's group of samples available for speech.
void iSPCH_SetCycleBits(VOXBANKHDR* header) {
    int fieldCount = header->parameterWidth & 0x7F;
    int sampleCount = header->sampleCount;
    int recordBytes = sampleCount * (fieldCount + 2);
    unsigned char* cycles = (unsigned char*)header
        + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
        + 4 * fieldCount;
    int groupCount = cycles[0];
    if (groupCount > 0) {
        unsigned int group = gGameNum % groupCount;
        unsigned int start = iSPCH_CycleBoundary(group, sampleCount, groupCount);
        int count = iSPCH_CycleBoundary(group + 1, sampleCount, groupCount) - start;
        int index = start / 8 + 1;
        int bit = start % 8;
        for (int i = 0; i < count; i++) {
            cycles[index] |= 1 << bit;
            if (bit++ == 7) {
                bit = 0;
                index++;
            }
        }
    }
}

// Registers a loaded sample bank and returns its handle, or -1 when the table has no room for it.
int SPCH_AddBank(char* data) {
    VOXBANKHDR* header = (VOXBANKHDR*)data;
    int handle = -1;
    if (gVoxBanks) {
        int position = iSPCH_FindInsertPosition(header);
        if (position < gNumBanks && position >= 0) {
            if (header->parameterWidth & 0x80) {
                iSPCH_SetCycleBits(header);
            }
            for (int i = gBankCount; i > position; i--) {
                gVoxBanks[i] = gVoxBanks[i - 1];
            }
            handle = gUniqueBankHandle;
            gVoxBanks[position].header = header;
            gVoxBanks[position].handle = handle;
            gUniqueBankHandle++;
            gBankCount++;
        }
    }
    return handle;
}

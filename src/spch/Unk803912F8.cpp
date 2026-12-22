// The banks of speech samples the game has loaded, and which of their samples may be picked.
#include "spch.h"
#include <stddef.h>
#include <string.h>

// Starts with no banks loaded.
void iSPCH_InitBankTable(void) {
    gSpchBanks = 0;
    gSpchBankCapacity = 0;
    gSpchBankCount = 0;
    gSpchNextBankHandle = 0;
}

// Forgets the bank table when the library shuts down.
void iSPCH_ResetBankTable(void) {
    gSpchBanks = 0;
    gSpchBankCapacity = 0;
    gSpchBankCount = 0;
    gSpchNextBankHandle = 0;
}

// Starts a new cycle: every bank that takes turns makes only this cycle's group of samples available.
void SPCH_SetCycle(unsigned int cycle) {
    if (gSpchInitialized) {
        gSpchCycle = cycle;
        if (gSpchBanks) {
            for (int i = 0; i < gSpchBankCapacity; i++) {
                VOXBANKHDR* header = gSpchBanks[i].header;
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
    gSpchBankCapacity = count;
    gSpchBanks = (SPCHBankEntry*)memory;
    if (memory) {
        for (int i = 0; i < count; i++) {
            gSpchBanks[i].handle = 0;
            gSpchBanks[i].header = 0;
        }
    }
}

// Finds where a bank belongs in the table, which is sorted by bank and subbank. A bank that is
// already loaded has no place.
short iSPCH_FindInsertPosition(VOXBANKHDR* header) {
    int first = 0;
    int last = gSpchBankCount - 1;
    if (gSpchBankCount == 0) {
        return 0;
    }
    while (first <= last) {
        int middle = (first + last) / 2;
        if (header->bank == gSpchBanks[middle].header->bank && header->subBank == gSpchBanks[middle].header->subBank) {
            break;
        }
        if ((middle == 0 &&
             ((header->bank == gSpchBanks[0].header->bank && header->subBank < gSpchBanks[0].header->subBank) ||
              header->bank < gSpchBanks[0].header->bank)) ||
            (((header->bank == gSpchBanks[middle].header->bank && header->subBank < gSpchBanks[middle].header->subBank) ||
              header->bank < gSpchBanks[middle].header->bank) &&
             ((header->bank == gSpchBanks[middle - 1].header->bank &&
               header->subBank > gSpchBanks[middle - 1].header->subBank) ||
              header->bank > gSpchBanks[middle - 1].header->bank))) {
            return middle;
        }
        if (header->bank > gSpchBanks[middle].header->bank ||
            (header->bank == gSpchBanks[middle].header->bank && header->subBank > gSpchBanks[middle].header->subBank)) {
            first = middle + 1;
            if (gSpchBanks[first].header == 0) {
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
    int last = gSpchBankCount - 1;
    if (gSpchBanks != 0 && gSpchBankCount != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            unsigned short entryBank = gSpchBanks[middle].header->bank;
            if (bank == entryBank) {
                handle = gSpchBanks[middle].handle;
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
    int last = gSpchBankCount - 1;
    if (gSpchBanks != 0 && gSpchBankCount != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            VOXBANKHDR* header = gSpchBanks[middle].header;
            if (bank == header->bank && subBank == header->subBank) {
                handle = gSpchBanks[middle].handle;
                return middle;
            }
            if (bank > gSpchBanks[middle].header->bank ||
                (bank == gSpchBanks[middle].header->bank && subBank > gSpchBanks[middle].header->subBank)) {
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
    if (gSpchBanks != 0 && bank >= 0) {
        unsigned short bound = gSpchBanks[bank].header->sampleBound;
        if (bound != 0xFFFF) {
            inBounds = sample < bound;
        }
    }
    return inBounds;
}

// Turns a bank's handle back into its place in the table.
int iSPCH_FindBankIndexFromHandle(int handle) {
    for (int i = 0; i < gSpchBankCount; i++) {
        if (gSpchBanks[i].handle == handle) {
            return i;
        }
    }
    return -1;
}

// Forgets a bank before its memory is released, closing the gap it leaves in the table.
void SPCH_RemoveBank(int handle) {
    if (gSpchBanks) {
        int index = iSPCH_FindBankIndexFromHandle(handle);
        if (index >= 0) {
            for (; index < gSpchBankCount; index++) {
                if (index == gSpchBankCount - 1) {
                    gSpchBanks[index].handle = 0;
                    gSpchBanks[index].header = 0;
                } else {
                    gSpchBanks[index].handle = gSpchBanks[index + 1].handle;
                }
                gSpchBanks[index].header = gSpchBanks[index + 1].header;
            }
            gSpchBankCount--;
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
        unsigned int group = gSpchCycle % groupCount;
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
    if (gSpchBanks) {
        int position = iSPCH_FindInsertPosition(header);
        if (position < gSpchBankCapacity && position >= 0) {
            if (header->parameterWidth & 0x80) {
                iSPCH_SetCycleBits(header);
            }
            for (int i = gSpchBankCount; i > position; i--) {
                gSpchBanks[i] = gSpchBanks[i - 1];
            }
            handle = gSpchNextBankHandle;
            gSpchBanks[position].header = header;
            gSpchBanks[position].handle = handle;
            gSpchNextBankHandle++;
            gSpchBankCount++;
        }
    }
    return handle;
}

// Packs an event's number and its database's keys into the word that events are queued with.
unsigned int iSPCH_PackEventSpec(unsigned char bankKey, unsigned char dataId, unsigned short event) {
    EventSpec spec;
    unsigned int packed;
    spec.dataId = dataId;
    spec.event = event;
    spec.bankKey = bankKey;
    memcpy(&packed, &spec, sizeof packed);
    return packed;
}

// Finds an event's record in a loaded database.
VoxEvent* iSPCH_SearchEventDat(VoxData* data, int event) {
    int eventCount = data->eventCount;
    for (int i = 0; i < eventCount; i++) {
        VoxEvent* entry = (VoxEvent*)((char*)data + iSPCH_GetTableOffset(data->eventOffsets, i));
        if (entry->eventId == event) {
            return entry;
        }
    }
    return 0;
}

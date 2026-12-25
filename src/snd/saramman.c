// Both SN maps place the audio RAM allocator in saramman.o.
// The preceding retail function at 0x803B5A18 has unresolved ownership.
#include "snd/cmn/sndarammem.h"
#include "snd/cmn/sndcmn.h"

SNDARAMSTATE sndaram;

// Reserves the allocation table in main memory before sample downloads begin.
void SNDARAM_init(int capacity) {
    SNDSYS_entercritical();
    sndaram.allocations = (SNDMEMREC *)SNDMEMI_allocz(capacity * sizeof(SNDMEMREC));
    SNDSYS_leavecritical();
    sndaram.capacity = capacity;
    sndaram.count = 0;
}

// Keeps usable ARAM within the supplied range and reserves block zero.
void SNDARAM_setpool(unsigned int address, int size) {
    sndaram.end = address + size;
    if (address <= 31) {
        address = 32;
    }
    sndaram.start = address;
    if (sndaram.start & 31) {
        sndaram.start = (sndaram.start + 31) & ~31U;
    }
    sndaram.start >>= 5;
    sndaram.end >>= 5;
}

// Discards the allocation table when the sound system shuts down.
void SNDARAM_restore() {
    if (sndaram.allocations) {
        SNDSYS_entercritical();
        SNDMEMI_free(sndaram.allocations);
        SNDSYS_leavecritical();
        sndaram.allocations = 0;
    }
}

// Intersects a candidate gap with the current pool, in ARAM blocks.
void SNDARAM_constrain(unsigned int *address, int *size) {
    unsigned int start = *address;
    if (start < sndaram.start) {
        *address = sndaram.start;
        *size -= *address - start;
    }
    if (*address + *size > sndaram.end) {
        *size = sndaram.end - *address;
    }
}

// Uses the first available ARAM gap and returns byte address zero when the pool is full.
unsigned int SNDARAM_alloc(int size) {
    int i = 0;
    if (sndaram.count >= sndaram.capacity) {
        return 0;
    }

    int blocks = (size + 31) >> 5;
    unsigned int address;
    int available;
    if (sndaram.count == 0) {
        address = sndaram.start;
        available = sndaram.end - address;
    } else {
        for (; i < sndaram.count; ++i) {
            SNDMEMREC *records = sndaram.allocations;
            if (i == 0) {
                address = sndaram.start;
            } else {
                address = records[i - 1].addr + records[i - 1].size;
            }
            available = records[i].addr - address;
            SNDARAM_constrain(&address, &available);
            if (blocks <= available) {
                for (int j = sndaram.count; j > i; --j) {
                    sndaram.allocations[j] = sndaram.allocations[j - 1];
                }
                break;
            }
        }
        if (i == sndaram.count) {
            SNDMEMREC *last = &sndaram.allocations[i - 1];
            address = last->addr + last->size;
            available = sndaram.end - address;
        }
    }
    if (i == sndaram.count) {
        SNDARAM_constrain(&address, &available);
        if (blocks > available) {
            return 0;
        }
    }

    sndaram.allocations[i].addr = address;
    sndaram.allocations[i].size = blocks;
    ++sndaram.count;
    return address << 5;
}

// Releases a block and preserves address order for the next first-fit allocation.
void SNDARAM_free(unsigned int address) {
    address >>= 5;
    for (int i = 0; i < sndaram.count; ++i) {
        SNDMEMREC *record = sndaram.allocations + i;
        if (record->addr == address) {
            --sndaram.count;
            for (; i < sndaram.count; ++i) {
                sndaram.allocations[i] = sndaram.allocations[i + 1];
            }
            return;
        }
    }
}

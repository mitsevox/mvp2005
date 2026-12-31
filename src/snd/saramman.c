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
    // The mask has no effect: the end is rounded down to 32 bytes at the bottom.
    sndaram.end = (address + size) & ~4;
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
    unsigned int address;
    int available;
    SNDMEMREC *current;
    SNDMEMREC *previous;
    SNDMEMREC *record;
    int i = 0;

    if (sndaram.count >= sndaram.capacity) {
        return 0;
    }
    size += 31;
    size >>= 5;
    if (sndaram.count == 0) {
        address = sndaram.start;
        available = sndaram.end - address;
        SNDARAM_constrain(&address, &available);
        if (size > available) {
            return 0;
        }
    } else {
        for (; i < sndaram.count; ++i) {
            current = &sndaram.allocations[i];
            if (i == 0) {
                address = sndaram.start;
                available = current->addr - address;
            } else {
                previous = &sndaram.allocations[i - 1];
                address = previous->addr + previous->size;
                available = current->addr - address;
            }
            SNDARAM_constrain(&address, &available);
            if (size <= available) {
                for (int j = sndaram.count; j > i; --j) {
                    sndaram.allocations[j] = sndaram.allocations[j - 1];
                }
                goto success;
            }
        }
        previous = &sndaram.allocations[i - 1];
        address = previous->addr + previous->size;
        available = sndaram.end - address;
        SNDARAM_constrain(&address, &available);
        if (size > available) {
            return 0;
        }
    }

success:
    record = &sndaram.allocations[i];
    record->addr = address;
    record->size = size;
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

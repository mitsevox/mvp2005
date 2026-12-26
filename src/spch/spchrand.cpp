// Draws random numbers that avoid the ones drawn lately, so that lines do not repeat too soon.
#include "spch.h"

unsigned int gSpchRandomState[6] = {0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64};

int gSpchRandomHistoryHead = 0;

SPCHRandomPick gSpchRandomHistory[32];

// Draws the next number from the speech library's own additive generator.
unsigned int iSPCH_EACrandom(void) {
    unsigned int carry = 0;
    unsigned int sum = gSpchRandomState[5] + gSpchRandomState[4];
    if (sum < gSpchRandomState[5] || sum < gSpchRandomState[4]) {
        carry = 1;
    }
    gSpchRandomState[4] = sum;
    sum = sum + gSpchRandomState[3] + carry;
    carry = sum < gSpchRandomState[3];
    gSpchRandomState[3] = sum;
    sum = sum + gSpchRandomState[2] + carry;
    carry = sum < gSpchRandomState[2];
    gSpchRandomState[2] = sum;
    sum = sum + gSpchRandomState[1] + carry;
    carry = sum < gSpchRandomState[1];
    gSpchRandomState[1] = sum;
    sum = sum + gSpchRandomState[0] + carry;
    gSpchRandomState[0] = sum;
    if (++gSpchRandomState[5] == 0) {
        if (++gSpchRandomState[4] == 0) {
            if (++gSpchRandomState[3] == 0) {
                if (++gSpchRandomState[2] == 0) {
                    if (++gSpchRandomState[1] == 0) {
                        sum = ++gSpchRandomState[0];
                    }
                }
            }
        }
    }
    return sum;
}

// Starts the speech random generator from one number.
void iSPCH_EACseedrandom(unsigned int seed) {
    gSpchRandomState[0] = seed + 0xf22d0e56U;
    gSpchRandomState[1] = gSpchRandomState[0] + 0x96041893U;
    gSpchRandomState[2] = gSpchRandomState[1] + 0x3df3b646U;
    gSpchRandomState[3] = gSpchRandomState[2] + 0x40dde76dU;
    gSpchRandomState[4] = gSpchRandomState[3] + 0x97327ae1U;
    gSpchRandomState[5] = gSpchRandomState[4] + 0xd1a9fbe7U;
}

// Looks for a value among the latest picks of its group. Returns how many of that group's picks came
// after it, or -1 when it isn't among the last historyLength.
int iSPCH_FindRandInQueue(unsigned short value, int historyLength, unsigned short group) {
    int age = -1;
    int slot;
    int seen;
    int checked;
    int done;
    if (historyLength > 32) {
        historyLength = 32;
    }
    slot = gSpchRandomHistoryHead;
    seen = 0;
    checked = 0;
    done = 0;
    do {
        if (seen < historyLength) {
            if (gSpchRandomHistory[slot].group == group) {
                seen++;
                if (gSpchRandomHistory[slot].value == value) {
                    done = 1;
                    age = seen - 1;
                }
            }
        } else {
            done = 1;
        }
        if (--slot < 0) {
            slot += 32;
        }
        if (++checked > 32) {
            done = 1;
        }
    } while (!done);
    return age;
}

// Remembers a pick in the ring of the latest 32.
void iSPCH_AddRandToQueue(unsigned short value, unsigned short group) {
    if (++gSpchRandomHistoryHead >= 32) {
        gSpchRandomHistoryHead = 0;
    }
    gSpchRandomHistory[gSpchRandomHistoryHead].value = value;
    gSpchRandomHistory[gSpchRandomHistoryHead].group = group;
}

// Forgets the previous picks, seeds the generator and throws away its first few numbers.
void iSPCH_InitRandom(unsigned int seed) {
    int i;
    int discard;
    for (i = 0; i < 32; i++) {
        gSpchRandomHistory[i].value = 0xFFFF;
        gSpchRandomHistory[i].group = 0xFFFF;
    }
    gSpchRandomHistoryHead = 0;
    seed += seed << 16;
    iSPCH_EACseedrandom(seed);
    discard = 32 - (int)seed % 32;
    for (i = 0; i < discard; i++) {
        iSPCH_Rand(10, -1);
    }
}

// Draws a number below range. A group other than -1 draws again while the number is among its latest
// picks. When every try was, the least recent one is remembered as the pick, though the last is returned.
int iSPCH_Rand(int range, int group) {
    int attempts = 0;
    int done = 0;
    int historyLength = range / 2;
    int bestAge = -1;
    unsigned short value;
    unsigned short remembered;

    if (historyLength > 10) {
        historyLength = 10;
    }
    value = ((iSPCH_EACrandom() >> 16) * range) >> 16;
    remembered = value;
    if (group != -1) {
        unsigned short historyGroup = group;
        do {
            int age = iSPCH_FindRandInQueue(value, historyLength, historyGroup);
            if (age == -1) {
                remembered = value;
                done = 1;
            } else if (age > bestAge) {
                bestAge = age;
                remembered = value;
            }
            if (++attempts >= 32) {
                done = 1;
            }
            if (!done) {
                value = ((iSPCH_EACrandom() >> 16) * range) >> 16;
            }
        } while (!done);
        iSPCH_AddRandToQueue(remembered, historyGroup);
    }
    return value;
}

// The queue's lookahead, and the generator and history behind the library's random picks.
#include "spch.h"

// Sets how far ahead of the clock the queue looks when it decides whether an event has expired.
void SPCH_SetQueueLookahead(unsigned int ticks) {
    gSpchQueueLookahead = ticks;
}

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

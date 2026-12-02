// The SN maps name SYNCTASK_add. Its neighboring dispatcher uses the same
// target table, with both edges of the candidate object still provisional.
#include "synctask.h"

#include "realsystem.h"

extern SYNCTASK lbl_806B96D8[16];
extern int lbl_806EEACC;
extern unsigned int lbl_806EEAD0;
extern volatile unsigned int lbl_806EEAE4;

// Reschedules a registered callback or publishes it in an available task slot.
extern "C" void SYNCTASK_add(int (*task)(int, int), int interval, int initialDelay) {
    int slot = -1;
    if (interval == -1)
        interval = 0;
    else if (interval == 0)
        interval = 1;

    int skip = lbl_806EEACC;
    ++lbl_806EEACC;
    for (int i = 0; i < 16; ++i) {
        int (*registered)(int, int) = lbl_806B96D8[i].task;
        if (registered == task)
            slot = i;
        else if (!registered && slot == -1) {
            if (skip)
                --skip;
            else
                slot = i;
        }
    }

    if (slot != -1) {
        int due = lbl_806EEAE4 + initialDelay;
        lbl_806B96D8[slot].interval = interval;
        lbl_806B96D8[slot].running = 0;
        lbl_806B96D8[slot].due = due;
        lbl_806B96D8[slot].task = task;
    }
    --lbl_806EEACC;
}

// Runs due callbacks and combines their result flags without reentering a running task.
int SYNCTASK_run(void* context) {
    int result = 0;
    lbl_806EEAD0 = lbl_806EEAE4;
    for (int i = 0; i < 16; ++i) {
        int (*task)(int, int) = lbl_806B96D8[i].task;
        if (task && (int)lbl_806EEAE4 >= lbl_806B96D8[i].due &&
            !lbl_806B96D8[i].running) {
            unsigned int tick = lbl_806EEAE4;
            lbl_806B96D8[i].running = 1;
            // port: The GameCube callback ABI passes context as a 32-bit word.
            result |= task((int)context, tick - lbl_806B96D8[i].due);
            int interval = lbl_806B96D8[i].interval;
            lbl_806B96D8[i].running = 0;
            lbl_806B96D8[i].due = lbl_806EEAE4 + interval;
        }
    }
    return result;
}

// Tasks that run now and then while the game waits.
#include "synctask.h"
#include "systemvars.h"

// The tasks that SYNCTASK_run calls when they are due.
static SYNCTASK sTasks[16];

static int sAddDepth = 0; // How many SYNCTASK_add calls are running.
static unsigned int sRunTick = 0; // The tick of the last SYNCTASK_run call. Nothing reads it.

// Reschedules a registered callback or publishes it in an available task slot.
extern "C" void SYNCTASK_add(int (*task)(int, int), int interval, int initialDelay) {
    int slot = -1;
    if (interval == -1)
        interval = 0;
    else if (interval == 0)
        interval = 1;

    int skip = sAddDepth;
    ++sAddDepth;
    for (int i = 0; i < 16; ++i) {
        int (*registered)(int, int) = sTasks[i].task;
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
        sTasks[slot].task = task;
        sTasks[slot].interval = interval;
        sTasks[slot].due = libticks + initialDelay;
        sTasks[slot].running = 0;
    }
    --sAddDepth;
}

// Runs due callbacks and combines their result flags without reentering a running task.
int SYNCTASK_run(void* context) {
    int result = 0;
    sRunTick = libticks;
    for (int i = 0; i < 16; ++i) {
        int (*task)(int, int) = sTasks[i].task;
        if (task && (int)libticks >= sTasks[i].due &&
            !sTasks[i].running) {
            unsigned int tick = libticks;
            sTasks[i].running = 1;
            result |= task((int)context, tick - sTasks[i].due);
            int interval = sTasks[i].interval;
            sTasks[i].running = 0;
            sTasks[i].due = libticks + interval;
        }
    }
    return result;
}

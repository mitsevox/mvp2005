#include "inittmr.h"
#include "systemvars.h"

#include <dolphin/os.h>

#include "realsystem.h"
#include "timerthread.h"

static unsigned char sAlarmInitialized = 0;
static unsigned char sTimerInitialized = 0;
// The alarm that drives the timer.
static OSAlarm sAlarm;

static void AlarmHandler(OSAlarm*, OSContext*);

// Initializes the SDK alarm service once, even if several subsystems use it.
void InitAlarm() {
    if (sAlarmInitialized == 0) {
        OSInitAlarm();
        ++sAlarmInitialized;
    }
}

// Starts the regular timer worker at the requested frequency, defaulting to 100 Hz.
int TIMER_init(int frequency) {
    if (sTimerInitialized != 0) {
        return TIMERhz;
    }
    if (frequency == 0) {
        frequency = 100;
    }
    TIMERhz = frequency;
    OSTime start = OSGetTime();
    OSTime period = (int)((float)OS_TIMER_CLOCK * (1.0f / frequency));
    ttInit();
    OSSetPeriodicAlarm(&sAlarm, start, period, AlarmHandler);
    sTimerInitialized = 1;
    REAL_addexit(TIMER_restore);
    return TIMERhz;
}

// Cancels the regular alarm and releases its timer worker reference.
void TIMER_restore() {
    if (sTimerInitialized != 0) {
        sTimerInitialized = 0;
        OSCancelAlarm(&sAlarm);
        ttKill();
    }
}

// Accounts for one elapsed timer tick and calls the registered periodic callbacks.
void ttDoTimerMsg() {
    ++ticks;
    ++libticks;
    for (int i = 0; i < 8; ++i) {
        if (tmrsub[i]) {
            tmrsub[i]();
        }
    }
}

// The alarm runs in interrupt context, so timer callbacks are deferred to the worker.
static void AlarmHandler(OSAlarm*, OSContext*) {
    ttMsg(TIMERMSG_TIMER);
}

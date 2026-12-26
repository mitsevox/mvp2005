#include "inittmr.h"
#include "systemvars.h"

#include <dolphin/os.h>

#include "realsystem.h"
#include "timerthread.h"

extern unsigned char lbl_806EEAB0;
extern unsigned char lbl_806EEAB1;
// The alarm that drives the timer.
OSAlarm lbl_806B82E0;

static void TimerAlarmCallback(OSAlarm*, OSContext*);

// Initializes the SDK alarm service once, even if several subsystems use it.
void InitAlarm() {
    if (lbl_806EEAB0 == 0) {
        OSInitAlarm();
        ++lbl_806EEAB0;
    }
}

// Starts the regular timer worker at the requested frequency, defaulting to 100 Hz.
int TIMER_init(int frequency) {
    if (lbl_806EEAB1 != 0) {
        return TIMERhz;
    }
    if (frequency == 0) {
        frequency = 100;
    }
    TIMERhz = frequency;
    OSTime start = OSGetTime();
    OSTime period = (int)((float)OS_TIMER_CLOCK * (1.0f / frequency));
    ttInit();
    OSSetPeriodicAlarm(&lbl_806B82E0, start, period, TimerAlarmCallback);
    lbl_806EEAB1 = 1;
    REAL_addexit(TIMER_restore);
    return TIMERhz;
}

// Cancels the regular alarm and releases its timer worker reference.
void TIMER_restore() {
    if (lbl_806EEAB1 != 0) {
        lbl_806EEAB1 = 0;
        OSCancelAlarm(&lbl_806B82E0);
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
static void TimerAlarmCallback(OSAlarm*, OSContext*) {
    ttMsg(TIMERMSG_TIMER);
}

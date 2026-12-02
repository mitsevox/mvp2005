#include "inittmr.h"

#include <dolphin/os.h>

#include "realsystem.h"
#include "timerthread.h"

extern unsigned char lbl_806EEAB0;
extern unsigned char lbl_806EEAB1;
extern int lbl_806EEADC;
extern volatile unsigned int lbl_806EEAE0;
extern volatile unsigned int lbl_806EEAE4;
extern OSAlarm lbl_806B82E0;
extern void (*lbl_8062EE40[8])();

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
    if (lbl_806EEAB1 == 0) {
        if (frequency == 0) {
            frequency = 100;
        }
        lbl_806EEADC = frequency;
        OSTime start = OSGetTime();
        OSTime period = (int)((float)OS_TIMER_CLOCK * (1.0f / frequency));
        ttInit();
        OSSetPeriodicAlarm(&lbl_806B82E0, start, period, TimerAlarmCallback);
        lbl_806EEAB1 = 1;
        REAL_addexit(TIMER_restore);
    }
    return lbl_806EEADC;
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
    ++lbl_806EEAE0;
    ++lbl_806EEAE4;
    for (int i = 0; i < 8; ++i) {
        if (lbl_8062EE40[i]) {
            lbl_8062EE40[i]();
        }
    }
}

// The alarm runs in interrupt context, so timer callbacks are deferred to the worker.
static void TimerAlarmCallback(OSAlarm*, OSContext*) {
    ttMsg(TIMERMSG_TIMER);
}

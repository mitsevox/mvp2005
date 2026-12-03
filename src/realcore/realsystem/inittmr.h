#ifndef REALCORE_REALSYSTEM_INITTMR_H
#define REALCORE_REALSYSTEM_INITTMR_H

void InitAlarm();
void ttDoTimerMsg();

extern "C" {
int TIMER_init(int frequency);
void TIMER_restore();
unsigned int TIMER_getticks();
int TIMER_getfrequency();
}

#endif

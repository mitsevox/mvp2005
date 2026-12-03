#ifndef REALCORE_REALSYSTEM_INITTMR_H
#define REALCORE_REALSYSTEM_INITTMR_H

void InitAlarm();
void ttDoTimerMsg();
void ttDoVTimerMsg();

extern void (*lbl_8062EE40[8])();

extern "C" {
int TIMER_init(int frequency);
void TIMER_restore();
unsigned int TIMER_getticks();
int TIMER_getfrequency();
void TIMER_removecallback(void (*callback)());
}

#endif

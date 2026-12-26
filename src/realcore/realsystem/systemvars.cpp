// The variables that the system library's files share: the functions that the timers call, the timers'
// counts and what happens when the game aborts.
#include "inittmr.h"
#include "systemvars.h"

// The functions that the variable timer calls.
void (*gVTimerCallbacks[8])() = {0};

// The functions that the regular timer calls.
void (*gTimerCallbacks[8])() = {0};

unsigned int lbl_806EEAD4 = 0;
int gDebugBreakEnabled = 0;
int lbl_806EEADC = 0;
volatile unsigned int lbl_806EEAE0 = 0;
volatile unsigned int lbl_806EEAE4 = 0;
int REALabortflag = 0;
void (*lbl_806EEAEC)(const char* format, ...) = SYSTEM_abortmessage;

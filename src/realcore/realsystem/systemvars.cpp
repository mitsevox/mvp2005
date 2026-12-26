// The variables that the system library's files share: the functions that the timers call, the timers'
// counts and what happens when the game aborts.
#include "systemvars.h"

// The functions that the variable timer calls.
void (*vbltmrsub[8])() = {0};

// The functions that the regular timer calls.
void (*tmrsub[8])() = {0};

unsigned int vblticks = 0;
int debugexit = 0;
int TIMERhz = 0;
volatile unsigned int ticks = 0;
volatile unsigned int libticks = 0;
int REALabortflag = 0;
void (*REALabortmessage)(const char* format, ...) = SYSTEM_abortmessage;

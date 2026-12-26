#ifndef REALCORE_REALSYSTEM_SYSTEMVARS_H
#define REALCORE_REALSYSTEM_SYSTEMVARS_H

extern void (*vbltmrsub[8])();

extern unsigned int vblticks;          // How often the variable timer has run.
extern int debugexit;             // Whether DEBUG_break stops the game.
extern int TIMERhz;                   // How often the regular timer runs in a second.
extern volatile unsigned int ticks; // How often the regular timer has run.
extern volatile unsigned int libticks; // The same count for the library's own tasks.
extern int REALabortflag;                  // Nothing reads it.

// What REAL_abortmessage hands its text to.
extern void (*REALabortmessage)(const char* format, ...);

extern "C" void SYSTEM_abortmessage(const char* format, ...);

#endif

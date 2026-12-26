#ifndef REALCORE_REALSYSTEM_SYSTEMVARS_H
#define REALCORE_REALSYSTEM_SYSTEMVARS_H

extern void (*gVTimerCallbacks[8])();

extern unsigned int lbl_806EEAD4;          // How often the variable timer has run.
extern int gDebugBreakEnabled;             // Whether DEBUG_break stops the game.
extern int lbl_806EEADC;                   // How often the regular timer runs in a second.
extern volatile unsigned int lbl_806EEAE0; // How often the regular timer has run.
extern volatile unsigned int lbl_806EEAE4; // The same count for the library's own tasks.
extern int REALabortflag;                  // Nothing reads it.

// What REAL_abortmessage hands its text to.
extern void (*lbl_806EEAEC)(const char* format, ...);

extern "C" void SYSTEM_abortmessage(const char* format, ...);

#endif

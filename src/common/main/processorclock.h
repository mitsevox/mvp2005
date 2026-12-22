// processorclock.h: reads the GameCube's processor clock. The header and function names are ours.
#ifndef PROCESSORCLOCK_H
#define PROCESSORCLOCK_H

// The processor cycles since the console was switched on. The hardware's time base counts once
// every twelve cycles.
inline unsigned int GetProcessorClock()
{
    unsigned int ticks;
    __asm__ volatile("mftb %0, 268" : "=r"(ticks));
    return ticks * 12;
}

#endif

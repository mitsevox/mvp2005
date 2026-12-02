// Both SN maps place these routines in signals.cpp. The adjacent units at
// 0x80400F54 and 0x80401010 remain unresolved.
#include "realcore/realsystem/realsystem.h"

// Initialize a signal with room for one pending notification.
BOOL SIGNAL_create(SIGNAL* signal) {
    OSInitMessageQueue((OSMessageQueue*)&signal->reserved[1], &signal->reserved[9], 1);
    return TRUE;
}

// Post a wakeup without blocking. A pending wakeup serves both sends if the queue is full.
void SIGNAL_set(SIGNAL* signal) {
    // port: The queue carries this address as a token. The waiter never dereferences it.
    void* message = 0;
    OSSendMessage((OSMessageQueue*)&signal->reserved[1], &message, 0);
}

// Wait for and consume one notification. Its payload is unused.
void SIGNAL_wait(SIGNAL* signal) {
    void* message;
    OSReceiveMessage((OSMessageQueue*)&signal->reserved[1], &message, 1);
}

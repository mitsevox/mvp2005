// Both SN maps place these mutex hooks in ssysveccsismutex.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"
#include "csis/csis.h"

namespace Snd {

// Shares the CSIS system mutex with sound clients.
void CsisMutexLock() {
    Csis::System::Lock();
}

// Releases the CSIS system mutex after a sound critical section.
void CsisMutexUnlock() {
    Csis::System::Unlock();
}

// Installs the CSIS mutex hooks when the lock hook still points elsewhere.
Result System::VectorToCsisMutex() {
    if (gMutexLockFn == CsisMutexLock) {
        return RESULT_OK;
    }
    gMutexLockFn = CsisMutexLock;
    gMutexUnlockFn = CsisMutexUnlock;
    return RESULT_OK;
}

} // namespace Snd

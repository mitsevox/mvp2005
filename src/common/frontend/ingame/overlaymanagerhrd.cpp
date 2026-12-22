#include "common/frontend/ingame/feeventhandlerhrd.h"
#include "common/frontend/ingame/overlaymanager.h"

// Both players have a scene of their own, each with its handler.
cOverlayManagerHRD::cOverlayManagerHRD(cTPScene** scenes, int count)
    : cOverlayManager(scenes, count) {
    for (int i = 0; i < count; ++i) {
        cFEEventHandlerHRD* handler = new ((cMemHeap*)0x400) cFEEventHandlerHRD(i, scenes[i]);
        AddHandler(i, (cFEEventHandler*)handler->GetInterface(FEHANDLER_EVENT_HANDLER));
    }
}

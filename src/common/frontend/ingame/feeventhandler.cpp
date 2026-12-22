#include "common/frontend/ingame/feeventhandler.h"

// Every handler belongs to one scene.
cFEEventHandler::cFEEventHandler(int index, cTPScene* scene) : mIndex(index), mScene(scene) {}

// On its own a handler is only that.
void* cFEEventHandler::GetInterface(int id) {
    if (id == FEHANDLER_EVENT_HANDLER)
        return this;
    return 0;
}

// The handler as that of a game, or 0.
cFEEventHandlerGame* cFEEventHandler::AsGame() {
    if (IsGame())
        return (cFEEventHandlerGame*)this;
    return 0;
}

// The handler as that of the pitching minigame, or 0.
cFEEventHandlerPMG* cFEEventHandler::AsPMG() {
    if (IsPMG())
        return (cFEEventHandlerPMG*)this;
    return 0;
}

// The handler as that of the batting minigame, or 0.
cFEEventHandlerBMG2* cFEEventHandler::AsBMG2() {
    if (IsBMG2())
        return (cFEEventHandlerBMG2*)this;
    return 0;
}

// A handler passes the events it does not know on to this one, which leaves them all.
int cFEEventHandler::OnEvent(int event, cGameEvent* payload, int value) {
    return FEHANDLER_NOT_MINE;
}

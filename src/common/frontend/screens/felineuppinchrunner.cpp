#include "common/frontend/screens/felineuppinchrunner.h"

#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFELineupPinchRunner::cFELineupPinchRunner(const char* name, bool visible, bool enabled, int x,
                                           int y, int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mCell1 = 0;
    mCell2 = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk160 = -1;
    mUnk164 = -1;
    mUnk230 = 0;
}

// Goes on to the next screen.
bool cFELineupPinchRunner::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPreviousReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNextReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnPrevious2Released(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchRunner::OnNext2Released(int pad) {
    return true;
}

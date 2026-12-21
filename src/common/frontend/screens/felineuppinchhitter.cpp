#include "common/frontend/screens/felineuppinchhitter.h"

#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFELineupPinchHitter::cFELineupPinchHitter(const char* name, bool visible, bool enabled, int x,
                                           int y, int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mCell1 = 0;
    mCell2 = 0;
    mUnk140 = 0;
    mUnk144 = 0;
    mUnk148 = 0;
    mUnk14C = 0;
    mUnk150 = -1;
    mUnk154 = -1;
    mUnk220 = 0;
    mUnk224 = 0;
    mUnk228 = 0;
    mUnk22C = 0;
}

// Leaves the screen, unless both flags that hold it back are set.
bool cFELineupPinchHitter::OnBack(int pad) {
    if (!mUnk228 || !mUnk22C)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPreviousReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNextReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnPrevious2Released(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext2(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFELineupPinchHitter::OnNext2Released(int pad) {
    return true;
}

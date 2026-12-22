#include "common/frontend/screens/fefnewload.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feutil.h"


// Has no state of its own.
cFEFNewLoad::cFEFNewLoad(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Forgets what was picked the last time.
void cFEFNewLoad::Init() {
    cFEMenuScreen::Init();
    ClearSeasonEndsShown();
}

// Has nothing of its own to do each frame.
void cFEFNewLoad::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFNewLoad::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFNewLoad::OnExited() {}

// Nothing to do.
void cFEFNewLoad::Unk238() {}

// Nothing to do.
void cFEFNewLoad::Unk240() {}

// Leaves the screen the way it was entered.
bool cFEFNewLoad::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes on to the next screen.
bool cFEFNewLoad::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves left in the menu.
bool cFEFNewLoad::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEFNewLoad::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEFNewLoad::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEFNewLoad::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// A pick in the menu goes on to the next screen.
bool cFEFNewLoad::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    }
    return false;
}

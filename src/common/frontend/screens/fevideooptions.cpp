#include "common/frontend/screens/fevideooptions.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fespingroup.h"

// Has nothing of its own to do each frame.
void cFEVideoOptions::Update() {
    cFEMenuScreen::Update();
}

// Goes on to the next screen.
bool cFEVideoOptions::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEVideoOptions::Unk248(int value) {
    return false;
}

// Moves up in the list of options.
bool cFEVideoOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of options stops scrolling.
bool cFEVideoOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of options.
bool cFEVideoOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of options stops scrolling.
bool cFEVideoOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Left was let go: the choice in the selected row stops turning back. The first row has none.
bool cFEVideoOptions::OnLeftReleased(int pad) {
    if (mCell->GetRow())
        mCell->GetSelectedCell()->AsGroup()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Right was let go: the choice in the selected row stops turning on. The first row has none.
bool cFEVideoOptions::OnRightReleased(int pad) {
    if (mCell->GetRow())
        mCell->GetSelectedCell()->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Leaves the name alone: the layout decides.
void cFEVideoOptions::GetNextScreen(char* name) {}

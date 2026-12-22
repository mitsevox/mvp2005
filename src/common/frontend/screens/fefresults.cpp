#include "common/frontend/screens/fefresults.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFEFResults::cFEFResults(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
}

// Makes room for nine pictures of players.
void cFEFResults::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFEFResults::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Moves left in the menu.
bool cFEFResults::OnLeft(int pad) {
    mResultsOption->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEFResults::OnLeftReleased(int pad) {
    mResultsOption->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEFResults::OnRight(int pad) {
    mResultsOption->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEFResults::OnRightReleased(int pad) {
    mResultsOption->OnRightReleased();
    return true;
}

// The pointer runs the selected command.
bool cFEFResults::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mResultsOption)
        OnAccept(GetId());
    return true;
}

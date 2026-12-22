#include "common/frontend/screens/feboxscores.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Has no state of its own.
cFEBoxScores::cFEBoxScores(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEBoxScores::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to do each frame.
void cFEBoxScores::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEBoxScores::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEBoxScores::OnExited() {}

// Remembers which part of the box score is in view.
void cFEBoxScores::Unk238() {
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    mUnk134 = grid->GetFirstVisibleRow();
    mUnk138 = grid->GetFirstVisibleColumn();
}

// Scrolls the first column to the row that is in view, after the box score itself has scrolled.
void cFEBoxScores::Unk240() {
    int t1 = Get("CELL", true)->AsGridGroup()->GetFirstVisibleRow();
    if (t1 != mUnk134) {
        cFEGridGroup* grid = Get("FIRSTCELL", true)->AsGridGroup();
        grid->SetFirstVisibleRow(t1);
        grid->SetHighlighted(true);
        grid->SetHighlighted(false);
    }
}

// Goes on to the next screen.
bool cFEBoxScores::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in both lists.
bool cFEBoxScores::OnUp(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnUp();
    Get("CELL", true)->AsGridGroup()->OnUp();
    return false;
}

// Up was let go: both lists stop scrolling.
bool cFEBoxScores::OnUpReleased(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnUpReleased();
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return false;
}

// Moves down in both lists.
bool cFEBoxScores::OnDown(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnDown();
    Get("CELL", true)->AsGridGroup()->OnDown();
    return false;
}

// Down was let go: both lists stop scrolling.
bool cFEBoxScores::OnDownReleased(int pad) {
    Get("FIRSTCELL", true)->AsGridGroup()->OnDownReleased();
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return false;
}

// Always false, as for any screen.
bool cFEBoxScores::Unk248(cFEElement* element) {
    return false;
}

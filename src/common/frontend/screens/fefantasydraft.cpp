#include "common/frontend/screens/fefantasydraft.h"

#include "common/frontend/femanager.h"

// Has no state of its own.
cFEFantasyDraft::cFEFantasyDraft(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFantasyDraft::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to set up.
void cFEFantasyDraft::OnEnter() {
    cFEMenuScreen::OnEnter();
}

// Takes the button and does nothing with it.
bool cFEFantasyDraft::OnDown(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEFantasyDraft::OnDownReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEFantasyDraft::OnUp(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEFantasyDraft::OnUpReleased(int pad) {
    return true;
}

// Goes on to the next screen.
bool cFEFantasyDraft::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEFantasyDraft::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEFantasyDraft::OnButton2(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEFantasyDraft::OnButton3(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

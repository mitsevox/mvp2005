#include "common/frontend/screens/fedraftconf.h"

#include "common/frontend/femanager.h"

// Has no state of its own.
cFEDraftConf::cFEDraftConf(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEDraftConf::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to set up.
void cFEDraftConf::OnEnter() {
    cFEMenuScreen::OnEnter();
}

// Takes the button and does nothing with it.
bool cFEDraftConf::OnDown(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEDraftConf::OnDownReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEDraftConf::OnUp(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFEDraftConf::OnUpReleased(int pad) {
    return true;
}

// Goes on to the next screen.
bool cFEDraftConf::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEDraftConf::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

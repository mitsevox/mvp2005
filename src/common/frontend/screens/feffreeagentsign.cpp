#include "common/frontend/screens/feffreeagentsign.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/screens/feautocomplete.h"

// Starts with nothing looked up or chosen.
cFEFFreeAgentSign::cFEFFreeAgentSign(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
    mStatus = 0;
    mUnk140 = 1;
    mUnk144 = 0;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFFreeAgentSign::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mCell->SetHighlighted(true);
    else
        mCell->SetHighlighted(false);
}

// Asks, with the AUTOCOMPLETE screen, to let the game sign the free agents.
void cFEFFreeAgentSign::AskToFinish(cFEMenuScreen* screen) {
    ((cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE"))->Open(19, screen, OnFinished);
}

// The popup about the free agents was answered: checks the teams again.
void cFEFFreeAgentSign::OnFreeAgentsDone(int choice, int screen) {
    ((cFEFFreeAgentSign*)cFEManager::Get()->GetScreen("FFREEAGENTSIGN"))->CheckRequirements();
}

// Moves up in the menu.
bool cFEFFreeAgentSign::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFFreeAgentSign::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFFreeAgentSign::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFFreeAgentSign::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFFreeAgentSign::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

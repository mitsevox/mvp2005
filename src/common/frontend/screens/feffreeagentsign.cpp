#include "common/frontend/screens/feffreeagentsign.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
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

// Asks whether to go on with the signings.
void cFEFFreeAgentSign::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, Unk8046488C, 0, 18098, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// Asks whether to end the signings; the days until then are simulated.
void cFEFFreeAgentSign::AskEndSigning() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, Unk80464A0C, 0, 18502, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// Asks, with the AUTOCOMPLETE screen, to let the game sign the free agents.
void cFEFFreeAgentSign::AskToFinish(cFEMenuScreen* screen) {
    ((cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE"))->Open(19, screen, OnFinished);
}

// The popup about the free agents was answered: checks the teams again.
void cFEFFreeAgentSign::OnFreeAgentsDone(int choice, int screen) {
    ((cFEFFreeAgentSign*)cFEManager::Get()->GetScreen("FFREEAGENTSIGN"))->CheckRequirements();
}

// The days are over: goes on to the screen that the layout calls DONE.
void cFEFFreeAgentSign::OnSimulationDone(int unused1, int unused2) {
    cFEFFreeAgentSign* screen = (cFEFFreeAgentSign*)cFEManager::Get()->GetScreen("FFREEAGENTSIGN");
    cFEScreenName name;
    name = "DONE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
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

// Runs the command of the selected row.
bool cFEFFreeAgentSign::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}

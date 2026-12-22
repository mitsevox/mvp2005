#include "common/frontend/screens/fefcontsignmenu.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/screens/feautocomplete.h"

// Closes a round of signings of the season; the number says whether the computer goes on with it.
extern "C" void fn_800A2F9C(cSeason* season, int);

// Releases the players of an organization who have no contract.
extern "C" void fn_80560A24(unsigned int organization);

// Has no state of its own.
cFEFContSignMenu::cFEFContSignMenu(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Moves up in the menu.
bool cFEFContSignMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFContSignMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFContSignMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Asks whether to go on although players have no contract yet.
void cFEFContSignMenu::AskContinue() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, Unk8044F284, 0, 18097, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// Asks whether to let the players go who have no contract yet.
void cFEFContSignMenu::AskRelease() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnReleaseAnswer, 0, 18500, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The answer to AskRelease: with yes the players without a contract are released, and the menu is
// left.
void cFEFContSignMenu::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        fn_80560A24(lbl_8061930C->GetLabelRowWord(0));
        fn_800A2F9C(cSeason::Get(), 0);
        OnFinished(owner);
        break;
    }
}

// Asks, with the AUTOCOMPLETE screen, to let the game sign the players.
void cFEFContSignMenu::AskToFinish(cFEMenuScreen* screen) {
    ((cFEAutoComplete*)cFEManager::Get()->GetScreen("AUTOCOMPLETE"))->Open(18, screen, OnFinished);
}

// Goes on to the screen that the layout calls DONE.
void cFEFContSignMenu::OnFinished(cFEMenuScreen* screen) {
    cFEScreenName name;
    name = "DONE";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// A pick in the menu runs the command with the number of its column.
bool cFEFContSignMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// Runs the command of the selected row.
bool cFEFContSignMenu::OnAccept(int pad) {
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}

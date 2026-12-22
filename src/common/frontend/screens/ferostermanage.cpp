#include "common/frontend/screens/ferostermanage.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"

#include <string.h>

// Loads the clubs and players of the disc again.
extern "C" void fn_8007295C(cDatabaseTableManager* manager);

// Sets the word at 0x31C of the popup before the next message is shown in it.
extern "C" void fn_80134D68(cFEPopup* popup);

// Has the computer set the rosters of an organization.
extern "C" void fn_8055EAFC(unsigned int organization);

// Sets the roster of a team without an organization.
extern "C" void fn_8055F5A0(unsigned int team);

// Starts with nothing looked up or chosen.
cFERosterManage::cFERosterManage(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk19C = 0;
}

// Has nothing of its own to find in the layout.
void cFERosterManage::Init() {
    cFEMenuScreen::Init();
}

// Runs the selected entry of the menu.
bool cFERosterManage::OnAccept(int pad) {
    RunSelected();
    return true;
}

// Moves up in the menu.
bool cFERosterManage::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFERosterManage::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFERosterManage::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFERosterManage::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs the entry.
bool cFERosterManage::OnPointer(cFEElement* element, int row, int column, int value) {
    return RunSelected();
}

// The answer to the question whether to put the original rosters back: with yes they come back and
// a message says so.
void cFERosterManage::OnResetAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        fn_8007295C(lbl_8061930C);
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        fn_80134D68(popup);
        popup->Set(owner, OnResetClosed, MayNotLeave, 14178, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        popup->Open();
        break;
    }
}

// Goes to the screen that was asked for.
void cFERosterManage::GetNextScreen(char* name) {
    name[0] = 0;
    strcpy(name, mUnk138);
}

// The selection in the menu is lit only while the screen has the controller.
void cFERosterManage::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// The answer to the question whether to let the computer set the roster.
void cFERosterManage::OnAutoRosterAnswer(int choice, cFEMenuScreen* owner) {
    cFERosterManage* screen = (cFERosterManage*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        if (!fn_80075948(lbl_8061930C, screen->mUnk19C))
            fn_8055F5A0(screen->mUnk19C);
        else
            fn_8055EAFC(screen->mUnk19C);
        screen->OnBack(0);
        break;
    }
}

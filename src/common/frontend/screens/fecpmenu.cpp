#include "common/frontend/screens/fecpmenu.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fetext.h"

// Starts without the parts of the layout.
cFECpMenu::cFECpMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mNavBar = 0;
    mMenu = 0;
}

// Finds the menu in the layout.
void cFECpMenu::OnEnter()
{
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mMenu = Get("MENU", true)->AsGridGroup();
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->AddAccept(COMMAND_ACCEPT);
}

// The row after.
bool cFECpMenu::OnDown(int pad)
{
    mMenu->OnDown();
    return true;
}

// The rows stop.
bool cFECpMenu::OnDownReleased(int pad)
{
    mMenu->OnDownReleased();
    return true;
}

// The row before.
bool cFECpMenu::OnUp(int pad)
{
    mMenu->OnUp();
    return true;
}

// The rows stop.
bool cFECpMenu::OnUpReleased(int pad)
{
    mMenu->OnUpReleased();
    return true;
}

// A click is the same as the button to accept. The GameCube has no pointer.
bool cFECpMenu::OnPointer(cFEElement* element, int row, int column, int value)
{
    OnNavBar(COMMAND_ACCEPT, 0);
    return true;
}

// The box closes after one frame, and then the editor opens.
void cFECpMenu::StartNewPlayer()
{
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetWait(this, 0, OnWaitDone, OnWaitOver, 14945, -1, 0.0f, 1);
    popup->SetOpenSound(0);
    popup->Open();
}

// Lets the box close.
void cFECpMenu::OnWaitOver(cFEMenuScreen* owner)
{
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetCloseSound(0);
    popup->EndWait();
}

// Opens the editor.
void cFECpMenu::OnWaitDone(cFEMenuScreen* owner)
{
    cFEScreenName name;
    name = "CREATE";
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The first row makes a new player. The others open the screen with the name of the button.
void cFECpMenu::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ACCEPT:
        if (mMenu->GetRow() != 0) {
            name = mMenu->GetSelectedCell()
                       ->GetType(FEELEMENT_TEXT_BUTTON, true)
                       ->AsTextButton()
                       ->mName;
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            StartNewPlayer();
        }
        break;
    }
}

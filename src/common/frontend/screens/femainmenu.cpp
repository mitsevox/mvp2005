#include "common/frontend/screens/femainmenu.h"

#include "common/frontend/fegridgroup.h"

// Takes the button and does nothing with it.
bool cFEMainMenu::OnPrevious(int pad) {
    return true;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEMainMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("CELL", true)->AsGridGroup()->SetHighlighted(enabled);
}

#include "common/frontend/screens/femainmenu.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fepictureloader.h"
#include "unk/unk_8043FDB8.h"

// Set in the build for the magazine disc.
extern int gOdmTest;

// Puts one of the names in the table 0x806193B8 to use, by its number.
extern "C" void fn_8007FDD4(cDatabaseTableManager* manager, int);

// Has the database start over with the first name of its table. The build for the magazine disc
// also shows faces of players.
void cFEMainMenu::Init() {
    cFEMenuScreen::Init();
    fn_8007FDD4(lbl_8061930C, 0);
    if (gOdmTest)
        cFEPictureLoader::Get()->SetSlotCount(9);
}

// Stops loading the faces.
void cFEMainMenu::OnExit() {
    if (gOdmTest)
        cFEPictureLoader::Get()->CancelLoads();
}

// Draws a random number and does nothing with it.
void cFEMainMenu::Unk804DEA24() {
    RangedRandInt(87);
}

// Takes the button and does nothing with it.
bool cFEMainMenu::OnPrevious(int pad) {
    return true;
}

// The selection in the menu is lit only while the screen has the controller.
void cFEMainMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("CELL", true)->AsGridGroup()->SetHighlighted(enabled);
}

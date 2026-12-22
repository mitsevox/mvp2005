#include "common/frontend/screens/fenewowneroptions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/febackimage.h"

// Loads the clubs and players of the disc again.
extern "C" void fn_8007295C(cDatabaseTableManager* manager);
// Uses a stored profile, or none for -1, with a controller.
extern "C" void fn_800E2944(int profile, int pad);
// Starts the season with the choices made in the menus.
extern "C" void fn_800E49DC();

// The rows from top to bottom.
static eFEOption sNewOwnerOptions[] = {
    OPTION_USER_PROFILE, OPTION_4D, OPTION_4E, OPTION_50, OPTION_4F, OPTION_51, OPTION_DIFFICULTY,
    OPTION_INJURIES, OPTION_SUSPENSIONS, OPTION_FIELDING_ERRORS, OPTION_14, OPTION_53, OPTION_15,
    OPTION_16, OPTION_17, OPTION_19, OPTION_1A, OPTION_1E, OPTION_1F, OPTION_RATING_BOOST, OPTION_28
};

// Lets the player leave without a question.
cFENewOwnerOptions::cFENewOwnerOptions(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sNewOwnerOptions), sNewOwnerOptions) {}

// Puts the owner mode's picture behind the menu.
void cFENewOwnerOptions::Init() {
    cFESmartOptions::Init();
    ((cFEBackImage*)cFEManager::Get()->GetScreen("BACKIMAGE"))->SetPicture("09bd");
}

// Only the title is its own.
void cFENewOwnerOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(22331);
}

// Has the player wait while the new game is made ready.
bool cFENewOwnerOptions::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    GetPopup()->SetWait(this, OnWaitFrame, OnWaitDone, OnWaitOver, 14945, -1, 1.2f, 1);
    GetPopup()->Open();
    MarkEntered();
    return true;
}

// Uses the profile that was picked, with the controller that accepted the menu.
void cFENewOwnerOptions::Start() {
    int pad = cFESettings::Get()->mData.mController;
    cFESmartOptions::OnAccept(pad);
    fn_800E2944(FindRow(OPTION_USER_PROFILE)->GetValue(), pad);
    cFEScreenName name;
    name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name, this);
}

// The season starts when the menu is gone.
void cFENewOwnerOptions::OnExited() {
    fn_800E49DC();
}

// The player can have the clubs and players of the disc back.
void cFENewOwnerOptions::DoWork() {
    if (FindRow(OPTION_4D)->GetValue() == 1 && !mWorkDone) {
        fn_8007295C(lbl_8061930C);
        mWorkDone = true;
    }
}

// Lets the box close.
void cFENewOwnerOptions::OnWaitOver(cFEMenuScreen* screen) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Unk2A8(0);
    popup->EndWait();
}

// The box is gone and the menu can go on.
void cFENewOwnerOptions::OnWaitDone(cFEMenuScreen* screen) {
    screen->SetUnk130(1);
    ((cFENewOwnerOptions*)screen)->Start();
}

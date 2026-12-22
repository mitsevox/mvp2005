#include "common/frontend/screens/femanageroptions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"

// Loads the clubs and players of the disc again.
extern "C" void fn_8007295C(cDatabaseTableManager* manager);
// Has the front end load what comes after the menus.
extern "C" void fn_800DB5F4();

// The rows from top to bottom.
static eFEOption sManagerOptions[] = {OPTION_INJURIES, OPTION_FIELDING_ERRORS, OPTION_14};

// Lets the player leave without a question.
cFEManagerOptions::cFEManagerOptions(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, false, 13156,
                      NUM_OPTIONS(sManagerOptions), sManagerOptions) {}

// Only the title is its own.
void cFEManagerOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(23300);
}

// Has the player wait while the clubs and players of the disc are loaded.
bool cFEManagerOptions::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    GetPopup()->SetWait(this, OnWaitFrame, OnWaitDone, OnWaitOver, 14945, -1, 1.2f, 1);
    GetPopup()->Open();
    MarkEntered();
    return true;
}

// Keeps the choices and goes on.
void cFEManagerOptions::Start() {
    cFESmartOptions::OnAccept(cFESettings::Get()->mData.mController);
    cFEScreenName name;
    name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// The menu is gone.
void cFEManagerOptions::OnExited() {
    fn_800DB5F4();
}

// Loads the clubs and players of the disc once.
void cFEManagerOptions::DoWork() {
    if (!mWorkDone) {
        fn_8007295C(lbl_8061930C);
        mWorkDone = true;
    }
}

// Lets the box close.
void cFEManagerOptions::OnWaitOver(cFEMenuScreen* screen) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Unk2A8(0);
    popup->EndWait();
}

// The box is gone and the menu can go on.
void cFEManagerOptions::OnWaitDone(cFEMenuScreen* screen) {
    screen->SetUnk130(1);
    ((cFEManagerOptions*)screen)->Start();
}

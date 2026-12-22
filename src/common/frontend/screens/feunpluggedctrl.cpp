#include "common/frontend/screens/feunpluggedctrl.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fecontrollermenu.h"

int CheckControllerAvailable(int slot, int checkMode);

// Does not watch during a demonstration, which nobody plays.
cFEUnpluggedCtrl::cFEUnpluggedCtrl(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEOverlay(name, false, enabled, x, y, width, height, layer), mIsOff(0), mWasPaused(0),
      mMissing(NO_CONTROLLER) {
    mControllers[0] = NO_CONTROLLER;
    mControllers[1] = NO_CONTROLLER;
    FindControllers();
    if (cFEManager::Get()->IsDemo())
        SetWatching(this, false);
}

// Lets the game go on if the message is still up.
cFEUnpluggedCtrl::~cFEUnpluggedCtrl() {
    if (mIsOff)
        SetSharing(0);
    if (cFEManager::Get()->GetInGame() && mMissing != NO_CONTROLLER)
        ResumeGame();
}

// Finds the controllers of the two sides.
void cFEUnpluggedCtrl::FindControllers() {
    if (cFEManager::Get()->GetInGame()) {
        mControllers[0] = GetController(0);
        mControllers[1] = GetController(1);
    } else {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        mControllers[0] = settings->mControllerSlots[0];
        mControllers[1] = settings->mControllerSlots[1];
    }
}

// The controller that was gone is back: goes on with the game.
bool cFEUnpluggedCtrl::OnButton4(int pad) {
    if (pad == mMissing) {
        ResumeGame();
        Close();
        return true;
    }
    return false;
}

// Lets the game go on, unless it stood still before.
void cFEUnpluggedCtrl::ResumeGame() {
    mMissing = NO_CONTROLLER;
    SetSharing(0);
    if (!mWasPaused) {
        gFirstGameLoop->mPaused = 0;
        EnableControllerRumble();
    }
    mWasPaused = 0;
}

// While the screen does not watch, the sticks do not move the players either.
void cFEUnpluggedCtrl::SetWatching(cFEScreen* screen, bool isWatching) {
    ((cFEUnpluggedCtrl*)screen)->mIsOff = !isWatching;
    SetSharing(!isWatching);
}

// Looks for a controller that is gone.
void cFEUnpluggedCtrl::Update() {
    if (!mVisible) {
        if (!mIsOff) {
            bool missing = false;
            if (mControllers[0] >= 0 && mControllers[0] <= 3 &&
                !CheckControllerAvailable(mControllers[0], 0)) {
                mMissing = mControllers[0];
                missing = true;
            }
            if (!missing && mControllers[1] >= 0 && mControllers[1] <= 3 &&
                !CheckControllerAvailable(mControllers[1], 0)) {
                mMissing = mControllers[1];
                missing = true;
            }
            if (missing) {
                PauseGame();
                ShowController(mMissing);
                Open();
                SetSharing(1);
                cFEControllerMenu* menu =
                    (cFEControllerMenu*)cFEManager::Get()->FindScreen("INGAMECTRLRMENU");
                if (menu)
                    menu->HideBackButton();
            }
        }
    } else if (!gFirstGameLoop->IsPaused()) {
        PauseGame();
    }
}

// Stops the game and the shaking, and remembers whether it stood still already.
void cFEUnpluggedCtrl::PauseGame() {
    if (!mWasPaused && gFirstGameLoop->IsPaused()) {
        mWasPaused = 1;
    } else {
        mWasPaused = 0;
        gFirstGameLoop->mPaused = 1;
        fn_802D7ADC();
    }
}

// Says which controller has to be put back.
void cFEUnpluggedCtrl::ShowController(int controller) {
    unsigned short text[200];
    cFEText* label = Get("LABEL", true)->AsText();
    USTR_sprintf(text, lbl_8061977C->GetText(23811), controller + 1, controller + 1);
    label->SetText(text);
}

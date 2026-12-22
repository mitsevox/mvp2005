#include "common/frontend/screens/feftodaysgame.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEFTodaysGame::cFEFTodaysGame(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
    mUnk138 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mUnk144 = 0;
    mUnk210 = 0;
    mUnk218 = 0;
    mPlayerInfoBar = 0;
    mLineupGrid = 0;
    mSpin = 0;
    mMatchupGrid = 0;
    mUserTeamLogo = 0;
    mWordmark = 0;
    mColorBar = 0;
    mGradient = 0;
    mLargeFace = 0;
    mFace = 0;
    mGameImpact = 0;
    mUnk248 = 1;
    mUnk24C = 0;
}

// Has nothing of its own to find in the layout.
void cFEFTodaysGame::Init() {
    cFEMenuScreen::Init();
}

// Stops loading pictures.
void cFEFTodaysGame::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}

// Shows the game of the given day.
void cFEFTodaysGame::Unk230(int value, int day) {
    Unk804A4558(day);
    Unk804A560C();
    Unk804A5854(mUnk210);
}

// Hides the picture of a player that does not belong to what the screen shows now.
void cFEFTodaysGame::Update() {
    cFEMenuScreen::Update();
    if (mLargeFace->mVisible && mUnk210 != 1)
        mLargeFace->SetVisible(false);
    if (mFace->mVisible && (mUnk210 == 0 || mUnk210 == 1))
        mFace->SetVisible(false);
}

// Turns to the page before, unless the player information bar is open.
bool cFEFTodaysGame::OnLeft(int pad) {
    if (!mUnk13C || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnPrevious(true);
    return true;
}

// Stops turning to the page before.
bool cFEFTodaysGame::OnLeftReleased(int pad) {
    if (!mUnk13C || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnPreviousReleased();
    return true;
}

// Turns to the page after, unless the player information bar is open.
bool cFEFTodaysGame::OnRight(int pad) {
    if (!mUnk13C || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnNext(true);
    return true;
}

// Stops turning to the page after.
bool cFEFTodaysGame::OnRightReleased(int pad) {
    if (!mUnk13C || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnNextReleased();
    return true;
}

// Goes on to the next screen.
bool cFEFTodaysGame::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the name empty: the layout decides.
void cFEFTodaysGame::GetNextScreen(char* name) {
    name[0] = 0;
}

// Does nothing: there is nothing to do after the popup.
void cFEFTodaysGame::Unk804A7284(int choice, int screen) {}

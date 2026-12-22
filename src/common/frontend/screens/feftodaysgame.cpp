#include "common/frontend/screens/feftodaysgame.h"

#include "common/frontend/femanager.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/feshape.h"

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
    mUnk21C = 0;
    mLineupGrid = 0;
    mSpin = 0;
    mMatchupGrid = 0;
    mUnk22C = 0;
    mUnk230 = 0;
    mUnk234 = 0;
    mUnk238 = 0;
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
    cOnDemandManager::Get()->CancelLoads();
}

// Hides the picture of a player that does not belong to what the screen shows now.
void cFEFTodaysGame::Update() {
    cFEMenuScreen::Update();
    if (mLargeFace->mVisible && mUnk210 != 1)
        mLargeFace->SetVisible(false);
    if (mFace->mVisible && (mUnk210 == 0 || mUnk210 == 1))
        mFace->SetVisible(false);
}

// Goes on to the next screen.
bool cFEFTodaysGame::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Does nothing: there is nothing to do after the popup.
void cFEFTodaysGame::Unk804A7284(int choice, int screen) {}

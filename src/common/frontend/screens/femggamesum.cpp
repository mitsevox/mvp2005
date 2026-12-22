#include "common/frontend/screens/femggamesum.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/feeventhandlerbmg2.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"

// The list is found when the screen comes up.
cFEMGGameSum::cFEMGGameSum(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mList(0) {}

// A demonstration goes on without showing anything.
void cFEMGGameSum::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (lbl_806192E0->mGames[0]->mSettings->mIsDemo == true) {
        SetVisible(false);
        OnNavBar(0, cFESettings::Get()->mData.mController);
        return;
    }
    ReadPadBackendWord();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(0, 6666, 0);
    navBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    switch (GetSceneType()) {
    case kSceneTypeBattingMinigame:
        ShowBatting();
        break;
    case kSceneTypePitchingMinigame:
        ShowPitching();
        break;
    }
}

// On to the high scores, which a demonstration and a franchise do not have.
void cFEMGGameSum::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad)) {
        switch (command) {
        case 0: {
            cFEScreenName name;
            if (cFEManager::Get()->IsDemo() || cFESettings::Get()->IsFranchise())
                name = "GAMEOVER";
            else
                name = "GAMEOVER_HS";
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
        }
    }
}

// How many of each kind of hit there were.
void cFEMGGameSum::ShowBatting() {
    cBattingScores* scores = cOverlayManager::sManager->GetBattingScores(GetSceneAt(0));
    mList = Get("CELL", true)->AsGridGroup();
    mList->SetRowCount(cBattingScores::NUM_COUNTS, false);
    mList->Init();
    for (int i = 0; i < cBattingScores::NUM_COUNTS; ++i) {
        mList->SetCellValue(i, 0, scores->GetCountText(i), FEELEMENT_TEXT);
        char text[32];
        sprintf(text, "%d", scores->mCounts[i]);
        mList->SetCellText(i, 1, text, FEELEMENT_TEXT);
    }
    mList->SetHighlighted(true);
    mList->SetRow(mList->GetVisibleRowCount());
}

// The rounds, the best of them, and how many of each kind of pitch there were.
void cFEMGGameSum::ShowPitching() {
    char text[100];
    cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
    cFEGroup* group = Get("GENERIC", true)->AsGroup();
    mList = group->Get("CELL", true)->AsGridGroup();
    cFEText* title = group->Get("TITLE1", true)->AsText();
    if (handler->mTimed == 0)
        title->SetTextId(281);
    cFEGroup* total = group->Get("TOTAL", true)->AsGroup();
    sprintf(text, "%d", handler->GetTotal());
    total->Get("SCORE", true)->AsText()->SetText(text);
    sprintf(text, "%d", handler->mRound + 1);
    mList->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", handler->GetBestRound());
    mList->SetCellText(1, 1, text, FEELEMENT_TEXT);
    int row = 2;
    for (int i = 0; i < cFEEventHandlerPMG::NUM_COUNTS; ++i) {
        sprintf(text, "%d", handler->mGameCounts[i]);
        mList->SetCellText(row, 1, text, FEELEMENT_TEXT);
        mList->SetCellValue(row, 0, handler->GetCountText(i), FEELEMENT_TEXT);
        ++row;
    }
    mList->SetRow(mList->GetVisibleRowCount() - 1);
}

// The controller that paused the game, or any when none did.
bool cFEMGGameSum::IsPadAllowed(int pad) {
    int owner = cFESettings::Get()->mData.mController;
    if (pad == owner || owner == -1)
        return true;
    return false;
}

// Moves the list.
bool cFEMGGameSum::OnUp(int pad) {
    if (IsPadAllowed(pad))
        mList->OnUp();
    return true;
}

// The list stops.
bool cFEMGGameSum::OnUpReleased(int pad) {
    if (IsPadAllowed(pad))
        mList->OnUpReleased();
    return true;
}

// Moves the list.
bool cFEMGGameSum::OnDown(int pad) {
    if (IsPadAllowed(pad))
        mList->OnDown();
    return true;
}

// The list stops.
bool cFEMGGameSum::OnDownReleased(int pad) {
    if (IsPadAllowed(pad))
        mList->OnDownReleased();
    return true;
}

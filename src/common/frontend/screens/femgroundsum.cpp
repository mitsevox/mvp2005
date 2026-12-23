#include "common/frontend/screens/femgroundsum.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/databaselocale.h"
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
#include "common/frontend/ingame/overlaymanagerbmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"

// The type of the game is read when the screen comes up.
cFEMGRoundSum::cFEMGRoundSum(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mSceneType(11), mList(0) {}

// The game waits. A demonstration goes on without showing anything.
void cFEMGRoundSum::OnEnter() {
    cFEMenuScreen::OnEnter();
    ReadPadBackendWord();
    gFirstGameLoop->mPaused = true;
    DisableControllerRumble();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(0, 6666, 0);
    navBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    mSceneType = GetSceneType();
    switch (mSceneType) {
    case kSceneTypeBattingMinigame:
        ShowBatting();
        break;
    case kSceneTypePitchingMinigame:
        ShowPitching();
        break;
    }
    if (lbl_806192E0->mGames[0]->mSettings->mIsDemo == true) {
        SetVisible(false);
        OnNavBar(0, cFESettings::Get()->mData.mController);
    }
}

// Hands the points of the whole game to the game's record.
void cFEMGRoundSum::KeepTotal() {
    switch (mSceneType) {
    case kSceneTypeBattingMinigame: {
        cBattingScores* scores = cOverlayManager::sManager->GetBattingScores(GetSceneAt(0));
        lbl_806192E0->mGames[0]->mGame.mScore = scores->mTotal;
        break;
    }
    case kSceneTypePitchingMinigame: {
        cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
        cBackend* backend = lbl_806192E0->mGames[0];
        backend->mGame.mScore = handler->GetTotal();
        break;
    }
    }
}

// On to the next round, or to the end of the game.
void cFEMGRoundSum::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad)) {
        switch (command) {
        case 0: {
            cFEScreenName name;
            if (cFESettings::Get()->GetStamp() == FE_STAMP_ENDOFGAME) {
                KeepTotal();
                name = "GAMEOVER";
            } else {
                name = "CONTINUE";
                if (mSceneType == kSceneTypePitchingMinigame)
                    cOverlayManager::sManager->AsPMG()->GetHandler()->StartNextRound();
                else if (mSceneType == kSceneTypeBattingMinigame)
                    cOverlayManager::sManager->AsBMG()->GetHandler()->StartNextRound();
            }
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
        }
    }
}

// The points of the round and the bonus, and the new total.
void cFEMGRoundSum::ShowBatting() {
    cBattingScores* scores = cOverlayManager::sManager->GetBattingScores(GetSceneAt(0));
    ShowRound(scores->mRound, Get("TITLE", false)->AsGroup());
    char text[100];
    sprintf(text, "%d", scores->mOldTotal);
    Get("PREVTOTALVAL", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mOldTotal);
    Get("BASEROUNDVAL", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mPitchesLeft);
    Get("PLEFTVAL", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mPitchBonus);
    Get("PLEFTBONUS", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mPitchPoints);
    Get("PLEFTTOTAL", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mRoundPoints);
    Get("BASEROUNDVAL", true)->AsText()->SetText(text);
    sprintf(text, "%d", scores->mTotal);
    Get("TOTALSCOREVAL", true)->AsText()->SetText(text);
    cFEGroup* result = Get("WINLOSS", false)->AsGroup();
    if (!cOverlayManager::sManager->IsFinished()) {
        result->Get("GAMEOVER", false)->SetVisible(false);
        result->Get("ROUNDPASS", false)->SetVisible(true);
    } else {
        result->Get("GAMEOVER", false)->SetVisible(true);
        result->Get("ROUNDPASS", false)->SetVisible(false);
    }
}

// The points of the round, the time that was left and the kinds of pitches. Without a clock there
// is a list of the pitches too, with the best of them in another colour.
void cFEMGRoundSum::ShowPitching() {
    char text[100];
    cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
    cFEGroup* group;
    if (handler->mTimed == 1) {
        Get("UNTIMED", true)->SetVisible(false);
        group = Get("TIMED", true)->AsGroup();
        mList = group->Get("CELL", true)->AsGridGroup();
        cFEGroup* result = group->Get("WINLOSS", false)->AsGroup();
        if (!cOverlayManager::sManager->IsFinished()) {
            result->Get("GAMEOVER", false)->SetVisible(false);
            result->Get("ROUNDPASS", false)->SetVisible(true);
        } else {
            result->Get("GAMEOVER", false)->SetVisible(true);
            result->Get("ROUNDPASS", false)->SetVisible(false);
        }
    } else {
        Get("TIMED", true)->SetVisible(false);
        group = Get("UNTIMED", true)->AsGroup();
        mList = group->Get("CELL", true)->AsGridGroup();
        cFEGridGroup* pitches = group->Get("SUMMARY", true)->AsGridGroup();
        int bestPitch = 0;
        int best = 0;
        for (int i = 0; i < cFEEventHandlerPMG::NUM_ROUND_PITCHES; ++i) {
            int points = handler->mPitchPoints[i];
            sprintf(text, "%d", points);
            pitches->SetCellText(i, 0, text, FEELEMENT_TEXT);
            if (points > best) {
                best = points;
                bestPitch = i;
            }
        }
        if (best > 0) {
            cFloatColor gold(230, 190, 16, 255);
            cFloatColor color = gold;
            pitches->GetCell(bestPitch, 0)
                ->GetType(FEELEMENT_TEXT, true)
                ->AsText()
                ->SetTextColor(color);
        }
    }
    group->SetVisible(true);
    ShowRound(handler->mRound + 1, group->Get("TITLE", false)->AsGroup());
    sprintf(text, "%d", handler->mRoundPoints);
    mList->SetCellText(0, 1, text, FEELEMENT_TEXT);
    int row = 1;
    if (handler->mTimed == 1) {
        int goal = handler->GetGoalPoints();
        if (goal != handler->GetRoundGoal()) {
            sprintf(text, "%d", goal);
            mList->SetCellText(1, 1, text, FEELEMENT_TEXT);
            row = 2;
        }
    }
    sprintf(text, "%d", handler->GetRoundGoal());
    mList->SetCellValue(row, 0, 23069, FEELEMENT_TEXT);
    mList->SetCellText(row, 1, text, FEELEMENT_TEXT);
    ++row;
    for (int i = 0; i < cFEEventHandlerPMG::NUM_COUNTS; ++i) {
        sprintf(text, "%d", handler->mRoundCounts[i]);
        mList->SetCellText(row, 1, text, FEELEMENT_TEXT);
        mList->SetCellValue(row, 0, handler->GetCountText(i), FEELEMENT_TEXT);
        ++row;
    }
    cFEGroup* total = group->Get("TOTAL", true)->AsGroup();
    sprintf(text, "%d", handler->GetTotal());
    total->Get("SCORE", true)->AsText()->SetText(text);
    mList->SetRowCount(row, false);
    mList->SetRow(mList->GetVisibleRowCount() - 1);
}

// The title names the round.
void cFEMGRoundSum::ShowRound(int round, cFEGroup* group) {
    cFEText* title = group->GetType(FEELEMENT_TEXT, true)->AsText();
    unsigned short text[20];
    USTR_sprintf(text, lbl_8061977C->GetText(10701), round);
    title->SetText(text);
}

// The controller that paused the game, or any when none did.
bool cFEMGRoundSum::IsPadAllowed(int pad) {
    int owner = cFESettings::Get()->mData.mController;
    if (pad == owner || owner == -1)
        return true;
    return false;
}

// Moves the list.
bool cFEMGRoundSum::OnUp(int pad) {
    if (mList && IsPadAllowed(pad))
        mList->OnUp();
    return true;
}

// The list stops.
bool cFEMGRoundSum::OnUpReleased(int pad) {
    if (mList && IsPadAllowed(pad))
        mList->OnUpReleased();
    return true;
}

// Moves the list.
bool cFEMGRoundSum::OnDown(int pad) {
    if (mList && IsPadAllowed(pad))
        mList->OnDown();
    return true;
}

// The list stops.
bool cFEMGRoundSum::OnDownReleased(int pad) {
    if (mList && IsPadAllowed(pad))
        mList->OnDownReleased();
    return true;
}

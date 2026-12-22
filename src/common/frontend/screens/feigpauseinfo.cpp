#include "common/frontend/screens/feigpauseinfo.h"

#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feminigamescores.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

extern "C" void fn_8011989C(cFEGroup* group, int sceneType, int gameOver);

// Whether the game is over is found out when the screen comes up.
cFEIGPauseInfo::cFEIGPauseInfo(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mIsGameOver(0) {}

// Fills the layout of the kind of game that is played and hides the others.
void cFEIGPauseInfo::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ENDOFGAME)
        mIsGameOver = 1;
    cTPScene* scene = GetSceneAt(0);
    int sceneType = scene->mBackend->mSettings->GetSceneType();
    const char* name = GetLayoutName(sceneType);
    cFEGroup* shown = 0;
    if (strlen(name))
        shown = Get(name, true)->AsGroup();
    switch (sceneType) {
    case kSceneTypeHomeRunShowdown:
        ShowShowdown(shown);
        break;
    case kSceneTypeBaseball:
        ShowGame(shown);
        break;
    case kSceneTypeBattingMinigame:
        ShowBatting(shown);
        break;
    case kSceneTypePitchingMinigame:
        ShowPitching(shown);
        break;
    }
    if (shown)
        shown->SetVisible(true);
    for (int i = 0; i <= 10; ++i) {
        const char* other = GetLayoutName(i);
        if (strlen(other)) {
            cFEElement* element = Find(other, true);
            if (element && element != shown)
                element->SetVisible(false);
        }
    }
}

// The name of the layout for a kind of game, or an empty text for those without one.
const char* cFEIGPauseInfo::GetLayoutName(int sceneType) {
    switch (sceneType) {
    case kSceneTypeBaseball:
        return "BASEBALL";
    case kSceneTypeHomeRunShowdown:
        return "HRD";
    case kSceneTypeBattingMinigame:
        return "BMG";
    case kSceneTypePitchingMinigame:
        return "PMG";
    }
    return "";
}

// Stops loading the faces that are not there yet.
void cFEIGPauseInfo::OnExit() {
    cFEMenuScreen::OnExit();
    switch (GetSceneAt(0)->mBackend->mSettings->GetSceneType()) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        cOnDemandManager::Get()->CancelLoads();
        break;
    }
}

// The inning, the runners, and who pitches to whom.
void cFEIGPauseInfo::ShowGame(cFEGroup* group) {
    if (group) {
        cFEGroup* center =
            group->Get("GAMEPAUSED", true)->AsGroup()->Get("BASEBALLCENTER", true)->AsGroup();
        ShowGameSituation(center);
        ShowRunners(center);
        ShowMatchup(group->Get("GAMEPAUSED", true)->AsGroup());
    }
}

// The two players of a showdown.
void cFEIGPauseInfo::ShowShowdown(cFEGroup* group) {
    if (group) {
        cOnDemandManager::Get()->SetFileLimit(2);
        int gameOver = GetSceneAt(0)->mBackend->mGameOver;
        fn_8011989C(group->Get("MINI", true)->AsGroup(),
                    GetSceneAt(0)->mBackend->mSettings->GetSceneType(), gameOver);
    }
}

// The batter of the batting minigame and his points, or only the final score once it is over.
void cFEIGPauseInfo::ShowBatting(cFEGroup* group) {
    char text[100];
    unsigned short round[100];
    cOnDemandManager::Get()->SetFileLimit(2);
    cFEGroup* playerGroup = group->Get("PLAYER", true)->AsGroup();
    cTPScene* scene = GetSceneAt(0);
    cPlayer* batter = scene->GetCurrentBatter();
    ShowPlayerName(batter, playerGroup, "NAME", false);
    cOnDemandManager::Get()->LoadFace(playerGroup->Get("SH1", true)->AsShape(), batter);
    unsigned int team = scene->mBackend->mGame.GetState()
                            ->GetTeam(scene->mBackend->mGame.GetState()->GetBattingSide())
                            ->mRecord.mKey;
    playerGroup->Get("TEAM", true)->AsShapeList()->SelectTeam(team, false);
    cBattingScores* scores = fn_800ABF3C(lbl_80619D10, GetSceneAt(0));
    int roundNumber;
    if (mIsGameOver != 1) {
        roundNumber = scores->mRound;
        sprintf(text, "%d", scores->mRoundPoints);
        group->Get("BASEROUNDVAL", true)->AsText()->SetText(text);
        sprintf(text, "%d", scores->mPoints);
        group->Get("PLEFTVAL", true)->AsText()->SetText(text);
        sprintf(text, "%d", scores->mTotal + scores->mRoundPoints);
        group->Get("TOTALSCOREVAL", true)->AsText()->SetText(text);
    } else {
        roundNumber = scores->mRound;
        group->Get("NOTGAMEOVER", true)->SetVisible(false);
        sprintf(text, "%d", scores->mTotal);
        group->Get("TOTALSCOREVAL", true)->AsText()->SetText(text);
    }
    USTR_sprintf(round, lbl_8061977C->GetText(9016), roundNumber);
    group->Get("ROUNDVAL", true)->AsText()->SetText(round);
}

// The pitcher of the pitching minigame and his points, in a round against the clock or with so many
// pitches.
void cFEIGPauseInfo::ShowPitching(cFEGroup* group) {
    char text[100];
    unsigned short round[100];
    cOnDemandManager::Get()->SetFileLimit(2);
    cFEGroup* playerGroup = group->Get("PLAYER", true)->AsGroup();
    cTPScene* scene = GetSceneAt(0);
    cPlayer* pitcher = scene->GetPlayer(kSlotPitcher);
    ShowPlayerName(pitcher, playerGroup, "NAME", false);
    cOnDemandManager::Get()->LoadFace(playerGroup->Get("SH1", true)->AsShape(), pitcher);
    unsigned int team = scene->mBackend->mGame.GetState()
                            ->GetTeam(scene->mBackend->mGame.GetState()->mState.GetFieldingSide())
                            ->mRecord.mKey;
    playerGroup->Get("TEAM", true)->AsShapeList()->SelectTeam(team, false);
    cPitchingScores* scores = fn_800AEC80(fn_800AB5C8(lbl_80619D10));
    cFEGroup* timed = group->Get("TIMED", true)->AsGroup();
    cFEGroup* untimed = group->Get("UNTIMED", true)->AsGroup();
    USTR_sprintf(round, lbl_8061977C->GetText(9016), scores->mRound + 1);
    group->Get("ROUNDVAL", true)->AsText()->SetText(round);
    if (scores->mTimed == 1) {
        timed->SetVisible(true);
        untimed->SetVisible(false);
        cFEGridGroup* cells = timed->Get("CELL", true)->AsGridGroup();
        sprintf(text, "%d", scores->mRoundPoints);
        cells->SetCellText(0, 0, text, FEELEMENT_TEXT);
        int seconds = fn_800B2048(scores);
        if (seconds == fn_800B2204(scores))
            seconds = 0;
        sprintf(text, "%d", seconds);
        cells->SetCellText(1, 0, text, FEELEMENT_TEXT);
        sprintf(text, "%d", fn_800B2204(scores));
        cells->SetCellText(2, 0, text, FEELEMENT_TEXT);
        sprintf(text, "%d", fn_800B1FCC(scores));
        cells->SetCellText(3, 0, text, FEELEMENT_TEXT);
    } else {
        timed->SetVisible(false);
        untimed->SetVisible(true);
        cFEGridGroup* cells = untimed->Get("CELL", true)->AsGridGroup();
        if (mIsGameOver == 1) {
            untimed->Get("PITCHES", true)->SetVisible(false);
            cells->SetCellVisible(0, 0, false);
        } else {
            sprintf(text, "%d", cPitchingScores::NUM_ROUND_PITCHES - scores->mPitchCount);
            cells->SetCellText(0, 0, text, FEELEMENT_TEXT);
            cells->SetCellVisible(0, 0, true);
            untimed->Get("PITCHES", true)->SetVisible(true);
        }
        sprintf(text, "%d", fn_800B1FCC(scores));
        cells->SetCellText(1, 0, text, FEELEMENT_TEXT);
    }
}

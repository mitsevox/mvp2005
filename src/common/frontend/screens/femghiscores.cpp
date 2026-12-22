#include "common/frontend/screens/femghiscores.h"

#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feminigamescores.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "gc/exception/gameloop.h"

// Reads one of the best results of the user profile: whose it is and how many points. The points
// are -1 when there is none.
extern "C" void fn_800A7404(void* profile, int game, int difficulty, int place,
                            unsigned short* player, int* points);

// The parts are found once the layout is read.
cFEMGHiScores::cFEMGHiScores(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mDifficulty(0),
      mSkillLevel(0), mSkills(0) {}

// Starts with the difficulty that was played.
void cFEMGHiScores::OnEnter() {
    cFEMenuScreen::OnEnter();
    ReadPadBackendWord();
    gFirstGameLoop->mPaused = true;
    fn_802D7ADC();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(0, 6666, 0);
    navBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    switch (lbl_806192E0->mGames[0]->mSettings->GetSceneType()) {
    case kSceneTypeBattingMinigame:
        Get("MINIGAME", true)->AsTextList()->SetIndex(0);
        break;
    case kSceneTypePitchingMinigame:
        Get("MINIGAME", true)->AsTextList()->SetIndex(1);
        break;
    }
    int skill = 0;
    switch (lbl_806192E0->mGames[0]->mSettings->mDifficulty[TEAM_AWAY]) {
    case 0:
        skill = 0;
        break;
    case 1:
        skill = 1;
        break;
    case 2:
        skill = 2;
        break;
    case 3:
        skill = 3;
        break;
    }
    mSkillLevel->SetIndex(skill);
    ShowScores();
}

// Finds the row with the difficulty.
void cFEMGHiScores::Init() {
    cFEMenuScreen::Init();
    mDifficulty = GetPath("DIFFICULTY")->AsGroup();
    mSkillLevel = mDifficulty->GetPath("SKILLLEVEL")->AsSpinGroup();
    mSkills = mSkillLevel->GetPath("SKILLS")->AsTextList();
}

// Another difficulty has a list of its own.
void cFEMGHiScores::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mSkillLevel)
        ShowScores();
}

// Shows the players and their points. The pitching minigame has two lists, with and without a clock.
void cFEMGHiScores::ShowScores() {
    void* profile = &lbl_806192E0->mGames[0]->mConditions->mUnkA0;
    int place = 0;
    int difficulty = 1;
    switch (mSkills->GetIndex()) {
    case 0:
        difficulty = 0;
        break;
    case 1:
        difficulty = 1;
        break;
    case 2:
        difficulty = 2;
        break;
    case 3:
        difficulty = 3;
        break;
    }
    int game = 0;
    switch (GetSceneType()) {
    case kSceneTypeBattingMinigame:
        game = 0;
        break;
    case kSceneTypePitchingMinigame:
        game = 2;
        if (fn_800AEC80(fn_800AB5C8(lbl_80619D10))->mTimed == 1)
            game = 1;
        break;
    }
    for (int i = 0; i < NUM_SCORES; ++i) {
        unsigned short player[12];
        char text[24];
        int points;
        fn_800A7404(profile, game, difficulty, place, player, &points);
        sprintf(text, "SCORES/CELL/X0Y%d", place);
        cFEGroup* group = GetPath(text)->AsGroup();
        cFEText* cell = group->GetPath("PLAYER")->AsText();
        if (points == -1)
            cell->SetText("");
        else
            cell->SetText(player);
        sprintf(text, "SCORES/CELL/X1Y%d", place);
        group = GetPath(text)->AsGroup();
        cell = group->GetPath("SCORE")->AsText();
        if (points == -1) {
            cell->SetText("");
        } else {
            sprintf(text, "%d", points);
            cell->SetText(text);
        }
        ++place;
    }
}

// Out of the minigame, or on.
void cFEMGHiScores::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad)) {
        switch (command) {
        case 0: {
            cFEScreenName name;
            name = "GAMEOVER";
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
        case 1: {
            cFEScreenName name;
            name = "CONTINUE";
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
        }
    }
}

// The controller that paused the game, or any when none did.
bool cFEMGHiScores::IsPadAllowed(int pad) {
    int owner = cFESettings::Get()->mData.mController;
    if (pad == owner || owner == -1)
        return true;
    return false;
}

// Goes to an easier difficulty.
bool cFEMGHiScores::OnLeft(int pad) {
    if (IsPadAllowed(pad))
        mSkillLevel->OnPrevious(true);
    return true;
}

// The arrow is let go.
bool cFEMGHiScores::OnLeftReleased(int pad) {
    if (IsPadAllowed(pad))
        mSkillLevel->OnPreviousReleased();
    return true;
}

// Goes to a harder difficulty.
bool cFEMGHiScores::OnRight(int pad) {
    if (IsPadAllowed(pad))
        mSkillLevel->OnNext(true);
    return true;
}

// The arrow is let go.
bool cFEMGHiScores::OnRightReleased(int pad) {
    if (IsPadAllowed(pad))
        mSkillLevel->OnNextReleased();
    return true;
}

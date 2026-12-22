#include "common/frontend/screens/feingameendofgame.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "gc/exception/gameloop.h"

// The names of the buttons, in the order of the choices.
static const char* sChoices[] = {"BOXSCORE", "REMATCH", "QUIT"};

// Fills the score by innings.
extern "C" void fn_800DA54C(cBackend* backend, int gameOver, cFEGridGroup* grid, int unk, int unk2);

// No box is up.
cFEIngameEndOfGame::cFEIngameEndOfGame(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0), mNavBar(0),
      mMenu(0), mUnk140(0) {}

// The button does nothing here.
bool cFEIngameEndOfGame::OnButton4(int pad) {
    return true;
}

// Neither does this one.
bool cFEIngameEndOfGame::OnBack(int pad) {
    return OnButton4(pad);
}

// Only the box score comes without a question.
bool cFEIngameEndOfGame::OnAccept(int pad) {
    switch (GetChoice()) {
    case CHOICE_BOXSCORE:
        Leave();
        break;
    case CHOICE_REMATCH:
        Ask(1300, pad);
        break;
    case CHOICE_QUIT:
        OnQuitPicked();
        Ask(14611, pad);
        break;
    }
    return true;
}

// The button is called what the screen is called. Quitting has no screen.
void cFEIngameEndOfGame::GetNextScreen(char* name) {
    name[0] = 0;
    if (GetUnk130() || GetChoice() != CHOICE_QUIT)
        strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// Nothing of its own.
void cFEIngameEndOfGame::Init() {
    cFEMenuScreen::Init();
}

// Stops the game and shows how it ended. A franchise has no rematch, and shows what the pitchers
// have won and lost so far.
void cFEIngameEndOfGame::OnEnter() {
    ReadPadBackendWord();
    gFirstGameLoop->mPaused = true;
    fn_802D7ADC();
    mMenu = Get("MENUOPTIONS", true)->AsGridGroup();
    ClearId();
    Get("GAMEPAUSED", true)->AsGroup()->SetVisible(false);
    bool canRematch = !cFESettings::Get()->IsFranchise();
    mMenu->SetRowEnabled(CHOICE_REMATCH, canRematch);
    cTPScene* scene = GetSceneAt(0);
    cBackend* backend = scene->mBackend;
    cFEGridGroup* scoreboard = Get("SCOREBOARD", true)->AsGridGroup();
    fn_800DA54C(backend, backend->mGameOver, scoreboard, 1, 0);
    int awayKey = backend->mGame.GetState()->GetTeam(TEAM_AWAY)->mRecord.mKey;
    Get("SL1", true)->AsShapeList()->SelectTeam(awayKey, false);
    int homeKey = backend->mGame.GetState()->GetTeam(TEAM_HOME)->mRecord.mKey;
    Get("SL2", true)->AsShapeList()->SelectTeam(homeKey, false);
    cFEGroup* backs = Get("LOGOBACKS", true)->AsGroup();
    backs->Get("STRIPES1", true)->AsShapeList()->SelectTeam(awayKey, false);
    backs->Get("STRIPES2", true)->AsShapeList()->SelectTeam(homeKey, false);
    ShowGameSituation(Get("BASEBALLCENTER", true)->AsGroup());
    cFEGroup* pitchers = Get("PITCHERINFO", true)->AsGroup();
    pitchers->SetVisible(true);
    Get("ENDOFGAME", true)->AsText()->SetTextId(6407);
    Get("ENDOFGAME1", true)->AsText()->SetTextId(6407);

    unsigned int homeRuns = scene->mBackend->mGame.GetState()->GetTeam(TEAM_HOME)->GetRuns();
    unsigned int awayRuns = scene->mBackend->mGame.GetState()->GetTeam(TEAM_AWAY)->GetRuns();
    int winner = homeRuns > awayRuns ? TEAM_HOME : TEAM_AWAY;
    int loser = winner == TEAM_HOME ? TEAM_AWAY : TEAM_HOME;
    cInGameTeam* team = scene->mBackend->mGame.GetState()->GetTeam(winner);
    cFEGroup* group = pitchers->Get("WIN", true)->AsGroup();
    int playerID = 0;
    if (FindWinningPitcher(team, &playerID)) {
        cPlayer* player = scene->GetPlayerByID(winner, playerID);
        ShowPlayerName(player, group, "NAME", true);
        ShowWins(player, team, group->Get("STATS", true)->AsGroup(), "STAT");
        ShowLosses(player, team, group->Get("STATS", true)->AsGroup(), "STAT1");
        bool franchise = cFESettings::Get()->IsFranchise();
        group->Get("STATS", true)->SetVisible(franchise);
    } else {
        group->SetVisible(false);
    }
    cInGameTeam* losers = scene->mBackend->mGame.GetState()->GetTeam(loser);
    group = pitchers->Get("LOSS", true)->AsGroup();
    int loserID = 0;
    if (FindLosingPitcher(losers, &loserID)) {
        cPlayer* player = scene->GetPlayerByID(loser, loserID);
        ShowPlayerName(player, group, "NAME", true);
        ShowWins(player, losers, group->Get("STATS", true)->AsGroup(), "STAT");
        ShowLosses(player, losers, group->Get("STATS", true)->AsGroup(), "STAT1");
        bool franchise = cFESettings::Get()->IsFranchise();
        group->Get("STATS", true)->SetVisible(franchise);
    } else {
        group->SetVisible(false);
    }
    int saverID = 0;
    if (FindSavingPitcher(team, &saverID)) {
        cFEGroup* group = pitchers->Get("SAVE", true)->AsGroup();
        group->SetVisible(true);
        cPlayer* player = scene->GetPlayerByID(winner, saverID);
        ShowPlayerName(player, group, "NAME", true);
        ShowSaves(player, team, group->Get("STATS", true)->AsGroup(), "STAT");
        bool franchise = cFESettings::Get()->IsFranchise();
        group->Get("STATS", true)->SetVisible(franchise);
    } else {
        pitchers->Get("SAVE", true)->AsGroup()->SetVisible(false);
    }
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(0, 6666);
}

// Nothing of its own.
void cFEIngameEndOfGame::OnExit() {
    cFEMenuScreen::OnExit();
}

// The same choices with the pointer.
bool cFEIngameEndOfGame::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        switch (GetChoice()) {
        case CHOICE_BOXSCORE:
            Leave();
            break;
        case CHOICE_REMATCH:
            Ask(1300, -1);
            break;
        case CHOICE_QUIT:
            OnQuitPicked();
            Ask(14611, -1);
            break;
        }
        return true;
    }
    return false;
}

// Moves the selection.
bool cFEIngameEndOfGame::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIngameEndOfGame::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIngameEndOfGame::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIngameEndOfGame::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Puts a yes or no question to the controller that chose. The menu waits behind it.
void cFEIngameEndOfGame::Ask(int textId, int pad) {
    if (mPopup)
        CloseBox();
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    SetEnabled(false);
    mNavBar->SetEnabled(false);
    mPopup->Set(this, OnAnswer, MayLeaveBox, textId, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(pad);
    mPopup->Open();
}

// Hides the box and gives the menu back.
void cFEIngameEndOfGame::CloseBox() {
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
    mPopup = 0;
    SetEnabled(true);
    mNavBar->SetEnabled(true);
}

// The question has to be answered.
bool cFEIngameEndOfGame::MayLeaveBox() {
    return false;
}

// Goes ahead, or not.
void cFEIngameEndOfGame::OnAnswer(int choice, cFEMenuScreen* owner) {
    cFEIngameEndOfGame* screen = (cFEIngameEndOfGame*)owner;
    switch (choice) {
    case 0:
        screen->OnDeclined();
        break;
    case 1:
        screen->Leave();
        break;
    }
    screen->CloseBox();
}

// Goes where the selected line leads. A rematch ends the game loop with the code that starts the
// same game again.
bool cFEIngameEndOfGame::Leave() {
    switch (GetChoice()) {
    case CHOICE_BOXSCORE:
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    case CHOICE_REMATCH:
        SetUnk130(1);
        gFirstGameLoop->mExitCode = 2;
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    case CHOICE_QUIT:
        SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    }
    return false;
}

// The menu's selection shows only while the menu is on.
void cFEIngameEndOfGame::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mMenu->SetHighlighted(enabled);
}

// The selected line.
int cFEIngameEndOfGame::GetChoice() {
    return FindChoice(
        mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->mName);
}

// The number of a button; the first one when the name is not known.
int cFEIngameEndOfGame::FindChoice(const char* name) {
    for (int choice = 0; choice < 3; ++choice) {
        if (strcmp(sChoices[choice], name) == 0)
            return choice;
    }
    return 0;
}

// Empty in the game.
void cFEIngameEndOfGame::OnQuitPicked() {}

// Empty in the game.
void cFEIngameEndOfGame::OnDeclined() {}

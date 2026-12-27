#include "common/frontend/screens/fefsimperinning.h"

#include "common/audio/audio.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <string.h>

// The seconds from one half-inning to the next, by speed.
static const float sHalfInningTimes[] = {1.0f, 0.5f, 0.25f};

// The groups are found once the layout is read.
cFEFsimperinning::cFEFsimperinning(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMode = MODE_WATCH;
    mIsGameOver = 0;
    mTeam = 0;
    mGame = kNoGame;
    mTime = 0.0f;
    mSpeed = SPEED_NORMAL;
    mUserSide = NUM_TEAM_SIDES;
    mOptions = 0;
    mRatingBoost = 0.0f;
    mRightPlayer = 0;
    mLeftPlayer = 0;
    mHomePitcher = 0;
    mAwayPitcher = 0;
}

// Finds the options and remembers how far the home club's ratings are raised.
void cFEFsimperinning::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mOptions = Get("OPTIONS", false)->AsGroup();
    mRatingBoost = gGameStore->mGames[0]->mGame.mState->mRatingBoost[TEAM_HOME];
}

// Shows the two clubs of the user's game with their pitchers. A game that begins runs at once; one
// that the user has stepped in to waits with the options. The simulator is set up again for a game
// that the user has played a part of. When the game is over the results come up instead.
void cFEFsimperinning::OnEnter() {
    cFEMenuScreen::OnEnter();
    FrontendAudio::Get()->Play(177);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Attach(this);
    mIsGameOver = 0;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int level = cFESettings::Get()->mData.mTeamLevel;
    mTeam = cFESettings::Get()->mData.GetLevelTeam();
    mGame = cFESettings::Get()->mData.mUnk608;
    if (calendar->HasAllStarGame(cSeason::Get()->GetCurrentDay(), kTeamLevelMajor)
        && level == kTeamLevelMajor)
        mTeam = GetAllStarTeam(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, mTeam));
    if (mGame == kNoGame || gDatabase->IsGamePlayed(mGame, level) == true
        || gGameStore->mGames[0]->IsGameOver() == true) {
        cFEScreenName name;
        name = "RESULTS";
        cFEManager::Get()->GoToScreen(name, this);
    }
    GetPath("PLAYERSBAR/LEFTPLAYER/FACE")->SetVisible(false);
    GetPath("PLAYERSBAR/RIGHTPLAYER/FACE")->SetVisible(false);
    cInGameState* state = gGameStore->mGames[0]->mGame.GetState();
    cInGameTeam* home = state->GetTeam(TEAM_HOME);
    cInGameTeam* away = state->GetTeam(TEAM_AWAY);
    unsigned int homeTeam = state->mTeams[TEAM_HOME].mRecord.mKey;
    unsigned int awayTeam = state->mTeams[TEAM_AWAY].mRecord.mKey;
    GetPath("PLAYERSBAR/PLAYERFRAME/AWAYLOGOSFADE")->AsShapeList()->SelectTeam(awayTeam, false);
    GetPath("PLAYERSBAR/PLAYERFRAME/HOMELOGOSFADE")->AsShapeList()->SelectTeam(homeTeam, false);
    if (mTeam == homeTeam)
        mUserSide = TEAM_HOME;
    else
        mUserSide = TEAM_AWAY;
    mHomeLogo = Get("BOXSCORE", true)->AsGroup()->Get("OPPLOGO1", true)->AsShapeList();
    mHomeLogo->SelectTeam(homeTeam, false);
    mAwayLogo = Get("BOXSCORE", true)->AsGroup()->Get("OPPLOGO", true)->AsShapeList();
    mAwayLogo->SelectTeam(awayTeam, false);
    mRightTeam = GetPath("PLAYERSBAR/RIGHTPLAYER/RIGHTGRADIENT")->AsShapeList();
    mRightTeam->SelectTeam(homeTeam, false);
    mLeftTeam = GetPath("PLAYERSBAR/LEFTPLAYER/RIGHTGRADIENT")->AsShapeList();
    mLeftTeam->SelectTeam(awayTeam, false);
    mRightPlayer = Get("RIGHTPLAYER", true)->AsGroup();
    mLeftPlayer = Get("LEFTPLAYER", true)->AsGroup();
    mHomePitcher = home->GetPlayerAtPosition(POSITION_PITCHER);
    mAwayPitcher = away->GetPlayerAtPosition(POSITION_PITCHER);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_SIM_MODE_PER_HALF_INNING) {
        ShowLineScore(gGameStore->mGames[0], mIsGameOver,
                      GetPath("BOXSCORE/BOXSCOREGRID")->AsGridGroup(), 0, 0);
        mAwayPitcher = ShowCurrentPitcher(mLeftPlayer, TEAM_AWAY, 0, 1);
        mHomePitcher = ShowCurrentPitcher(mRightPlayer, TEAM_HOME, 0, 1);
        SetMode(MODE_WATCH);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_SIM_MODE_PER_HALF_INNING_INTERVENED) {
        ShowLineScore(gGameStore->mGames[0], mIsGameOver,
                      GetPath("BOXSCORE/BOXSCOREGRID")->AsGridGroup(), 0, 0);
        mAwayPitcher = ShowCurrentPitcher(mLeftPlayer, TEAM_AWAY, 0, 1);
        mHomePitcher = ShowCurrentPitcher(mRightPlayer, TEAM_HOME, 0, 1);
        SetMode(MODE_INTERVENE);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_SIM_RESUME_AFTER_INTERVENE) {
        cSeason::Get()->SetUpSimulator();
        ShowLineScore(gGameStore->mGames[0], mIsGameOver,
                      GetPath("BOXSCORE/BOXSCOREGRID")->AsGridGroup(), 0, 0);
        mAwayPitcher = ShowCurrentPitcher(mLeftPlayer, TEAM_AWAY, 0, 1);
        mHomePitcher = ShowCurrentPitcher(mRightPlayer, TEAM_HOME, 0, 1);
        SetMode(MODE_INTERVENE);
    } else {
        cSeason::Get()->SetUpSimulator();
        ShowLineScore(gGameStore->mGames[0], mIsGameOver,
                      GetPath("BOXSCORE/BOXSCOREGRID")->AsGridGroup(), 0, 1);
        mAwayPitcher = ShowCurrentPitcher(mLeftPlayer, TEAM_AWAY, 0, 1);
        mHomePitcher = ShowCurrentPitcher(mRightPlayer, TEAM_HOME, 0, 1);
        SetMode(MODE_INTERVENE);
    }
}

// Stops loading pictures.
void cFEFsimperinning::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Simulates the half innings that are due at the speed that is picked and shows the score and the
// pitchers. The results come up when the game is over.
void cFEFsimperinning::Update() {
    cFEMenuScreen::Update();
    if (!mIsGameOver && mMode == MODE_WATCH) {
        int isOver = 0;
        mTime += 1.0f / 60.0f;
        while (mTime >= sHalfInningTimes[mSpeed]) {
            isOver = cSeason::Get()->SimulateHalfInning();
            ShowLineScore(gGameStore->mGames[0], isOver,
                          GetPath("BOXSCORE/BOXSCOREGRID")->AsGridGroup(), 0, 0);
            mAwayPitcher = ShowCurrentPitcher(mLeftPlayer, TEAM_AWAY, mAwayPitcher, 0);
            mHomePitcher = ShowCurrentPitcher(mRightPlayer, TEAM_HOME, mHomePitcher, 0);
            mTime -= sHalfInningTimes[mSpeed];
            if (isOver)
                break;
        }
        if (isOver) {
            cFEScreenName name;
            name = "RESULTS";
            cFEManager::Get()->GoToScreen(name, this);
        }
    }
}

// Accept stops the game to step in, and then takes the picked option: go on watching, give the
// orders for each at bat, or play the rest. The third command swaps the two tables below the
// pitchers.
void cFEFsimperinning::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        SetMode(MODE_INTERVENE);
        break;
    case COMMAND_ACCEPT:
        switch (mMode) {
        case MODE_WATCH:
            FrontendAudio::Get()->Play(157);
            SetMode(MODE_INTERVENE);
            break;
        case MODE_INTERVENE: {
            FrontendAudio::Get()->Play(157);
            const char* option = mOptions->Get("INTERVENEOPTION", false)
                                     ->AsGridGroup()
                                     ->GetSelectedCell()
                                     ->GetType(FEELEMENT_TEXT_BUTTON, true)
                                     ->mName;
            if (!strcmp(option, "CONTINUE")) {
                gGameStore->mGames[0]->mConditions->mShortGame = true;
                SetMode(MODE_WATCH);
            } else if (!strcmp(option, "PERATBAT")) {
                cDatabaseTableManager* database = gDatabase;
                unsigned int organization = database->GetLabelRowWord(0);
                cBackend* game = gGameStore->mGames[0];
                unsigned int homeTeam = game->mGame.GetState()->GetTeam(TEAM_HOME)->GetTeamID();
                if (game->IsSeasonAllStarGame() == true) {
                    unsigned int team = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
                    if (GetAllStarTeam(database->ReadLookupIntByKey(TEAM_LEAGUE, team)) == homeTeam) {
                        game->GetSettings()->SetController(TEAM_HOME, pad);
                        game->GetSettings()->SetController(TEAM_AWAY, -1);
                    } else {
                        game->GetSettings()->SetController(TEAM_HOME, -1);
                        game->GetSettings()->SetController(TEAM_AWAY, pad);
                    }
                } else if (database->GetOrganization(homeTeam) == organization) {
                    game->GetSettings()->SetController(TEAM_HOME, pad);
                    game->GetSettings()->SetController(TEAM_AWAY, -1);
                } else {
                    game->GetSettings()->SetController(TEAM_HOME, -1);
                    game->GetSettings()->SetController(TEAM_AWAY, pad);
                }
                cFEScreenName name;
                name = option;
                cFEManager::Get()->GoToScreen(name, this);
            } else if (!strcmp(option, "PLAY")) {
                cSeason::Get()->ChooseFavorite();
                cFEScreenName name;
                name = option;
                cFEManager::Get()->GoToScreen(name, this);
            }
            break;
        }
        }
        break;
    case COMMAND_SWAP_STATISTICS: {
        FrontendAudio::Get()->Play(163);
        cFEGridGroup* table = GetPath("PLAYERSBAR/LEFTPLAYER/CELL1")->AsGridGroup();
        if (table->mVisible) {
            table->SetVisible(false);
            GetPath("PLAYERSBAR/RIGHTPLAYER/CELL1")->AsGridGroup()->SetVisible(false);
            GetPath("PLAYERSBAR/LEFTPLAYER/CELL2")->AsGridGroup()->SetVisible(true);
            GetPath("PLAYERSBAR/RIGHTPLAYER/CELL2")->AsGridGroup()->SetVisible(true);
        } else {
            table->SetVisible(true);
            GetPath("PLAYERSBAR/RIGHTPLAYER/CELL1")->AsGridGroup()->SetVisible(true);
            GetPath("PLAYERSBAR/LEFTPLAYER/CELL2")->AsGridGroup()->SetVisible(false);
            GetPath("PLAYERSBAR/RIGHTPLAYER/CELL2")->AsGridGroup()->SetVisible(false);
        }
        break;
    }
    }
}

// Turns the speed back, down to the slowest, or moves left among the three ways to go on: with the
// simulation, with one plate appearance at a time, or in the game itself.
bool cFEFsimperinning::OnLeft(int pad) {
    switch (mMode) {
    case MODE_WATCH:
        if (GetPath("SIMSPEED/SG/SIMSPEED")->AsTextList()->GetTextId() != 15515)
            GetPath("SIMSPEED/SG")->AsSpinGroup()->OnPrevious(true);
        break;
    case MODE_INTERVENE:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnLeft();
        break;
    }
    return true;
}

// Left was let go: the row in use stops turning.
bool cFEFsimperinning::OnLeftReleased(int pad) {
    switch (mMode) {
    case MODE_WATCH:
        GetPath("SIMSPEED/SG")->AsSpinGroup()->OnPreviousReleased();
        break;
    case MODE_INTERVENE:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnLeftReleased();
        break;
    }
    return true;
}

// Turns the speed on, up to the fastest, or moves right among the three ways to go on.
bool cFEFsimperinning::OnRight(int pad) {
    switch (mMode) {
    case MODE_WATCH:
        if (GetPath("SIMSPEED/SG/SIMSPEED")->AsTextList()->GetTextId() != 15517)
            GetPath("SIMSPEED/SG")->AsSpinGroup()->OnNext(true);
        break;
    case MODE_INTERVENE:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnRight();
        break;
    }
    return true;
}

// Right was let go: the row in use stops turning.
bool cFEFsimperinning::OnRightReleased(int pad) {
    switch (mMode) {
    case MODE_WATCH:
        GetPath("SIMSPEED/SG")->AsSpinGroup()->OnNextReleased();
        break;
    case MODE_INTERVENE:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnRightReleased();
        break;
    }
    return true;
}

// A click on the options of either mode works as accept.
bool cFEFsimperinning::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()
        || element == mOptions->Get("SIMGAMEOPTION", false)->AsGridGroup())
        OnNavBar(COMMAND_ACCEPT, ((cFEElement*)cell)->GetId());
    return true;
}

// Remembers the speed that the row was turned to, and shows it.
void cFEFsimperinning::OnSpin(cFESpinGroup* spin, bool next) {
    if (!next) {
        if (mSpeed != SPEED_SLOW)
            mSpeed--;
    } else {
        if (mSpeed != SPEED_FAST)
            mSpeed++;
    }
    spin->SetIndex(mSpeed);
}

// Offers the two buttons of the options while they are in use, and nothing else.
void cFEFsimperinning::UpdateNavBar() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Remove(0);
    navBar->Remove(1);
    navBar->Remove(3);
    switch (mMode) {
    case MODE_WATCH:
    case MODE_INTERVENE:
        navBar->AddAccept(COMMAND_ACCEPT);
        navBar->Add(2, 16327, COMMAND_SWAP_STATISTICS);
        break;
    }
}

// Shows the simulation with its speed, or stops it and offers the options to step in.
void cFEFsimperinning::SetMode(int mode) {
    mMode = mode;
    UpdateNavBar();
    switch (mMode) {
    case MODE_WATCH: {
        cFEGridGroup* grid = mOptions->Get("INTERVENEOPTION", true)->AsGridGroup();
        grid->SetHighlighted(false);
        grid->SetVisible(false);
        Get("TITLES", false)->AsGroup()->Get("INTERVENTION", true)->SetVisible(false);
        Get("PLAYERSBAR", false)->SetVisible(false);
        Get("BOXSCORE", false)->SetVisible(false);
        grid = mOptions->Get("SIMGAMEOPTION", true)->AsGridGroup();
        grid->SetVisible(true);
        grid->SetHighlighted(true);
        Get("TITLES", false)->AsGroup()->Get("SIMGAME", true)->SetVisible(true);
        Get("PLAYERSBAR", false)->SetVisible(true);
        Get("BOXSCORE", false)->SetVisible(true);
        Get("SIMSPEED", false)->SetVisible(true);
        GetPath("SIMSPEED/SG")->AsSpinGroup()->SetIndex(mSpeed);
        break;
    }
    case MODE_INTERVENE: {
        cFEGridGroup* grid = mOptions->Get("SIMGAMEOPTION", true)->AsGridGroup();
        grid->SetHighlighted(false);
        grid->SetVisible(false);
        Get("TITLES", false)->AsGroup()->Get("SIMGAME", true)->SetVisible(false);
        Get("PLAYERSBAR", false)->SetVisible(false);
        Get("BOXSCORE", false)->SetVisible(false);
        Get("SIMSPEED", false)->SetVisible(false);
        grid = mOptions->Get("INTERVENEOPTION", true)->AsGridGroup();
        grid->SetVisible(true);
        grid->SetHighlighted(true);
        Get("TITLES", false)->AsGroup()->Get("INTERVENTION", true)->SetVisible(true);
        Get("PLAYERSBAR", false)->SetVisible(true);
        Get("BOXSCORE", false)->SetVisible(true);
        break;
    }
    }
}

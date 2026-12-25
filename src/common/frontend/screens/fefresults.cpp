#include "common/frontend/screens/fefresults.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fenotifiedsimprog.h"
#include "realcore/realstd/ustr.h"

#include <string.h>
#include <stdio.h>

// Set when the menus are left to run by themselves: questions are answered without the user.
extern int lbl_8061A48C;

// Starts with nothing looked up or chosen.
cFEFResults::cFEFResults(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
    mGame = 0;
}

// Makes room for nine pictures of players.
void cFEFResults::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Shows the result of the game that is over and offers what can be done next. An owner has more to
// do after a game of the major league club in his own park and after an all-star game there, but not
// in spring training.
void cFEFResults::OnEnter() {
    cFEMenuScreen::OnEnter();
    FrontendAudio::Get()->Play(177);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    int isHost = 0;
    cBackend* game = lbl_806192E0->GetGame(0);
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int awayTeam = game->mGame.GetState()->GetTeam(TEAM_AWAY)->GetTeamID();
    unsigned int homeTeam = game->mGame.GetState()->GetTeam(TEAM_HOME)->GetTeamID();
    unsigned int organization = database->GetLabelRowWord(0);
    unsigned int majorTeam = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    if (organization) {
        mTeam = cFESettings::Get()->mData.GetUnk600Payload();
        if (game->IsSeasonAllStarGame() == 1) {
            mTeam = GetAllStarTeam(database->ReadLookupIntByKey(TEAM_LEAGUE, mTeam));
            int team = cFESettings::FindTeam(majorTeam);
            isHost = HostsAllStarGame(team, cSeason::Get()->GetCurrentDay()) == 1;
        }
    } else if (game->GetSettings()->GetController(TEAM_HOME) != -1) {
        mTeam = homeTeam;
    } else if (game->GetSettings()->GetController(TEAM_AWAY) != -1) {
        mTeam = awayTeam;
    } else {
        mTeam = 0;
    }
    mGame = cFESettings::Get()->mData.mUnk608;
    GetPath("PLAYERSBAR/LEFTPLAYER/FACE")->SetVisible(false);
    GetPath("PLAYERSBAR/RIGHTPLAYER/FACE")->SetVisible(false);
    cFEGroup* score = Get("TEAMSCORE", false)->AsGroup();
    mHomeTeamNames = score->Get("HOMETEAMNAME", true)->AsTextList();
    mHomeTeamNames->SelectTeam(homeTeam, false);
    mAwayTeamNames = score->Get("AWAYTEAMNAME", true)->AsTextList();
    mAwayTeamNames->SelectTeam(awayTeam, false);
    mHomeLogos = score->Get("HOMELOGOS", true)->AsShapeList();
    mHomeLogos->SelectTeam(homeTeam, false);
    mAwayLogos = score->Get("AWAYLOGOS", true)->AsShapeList();
    mAwayLogos->SelectTeam(awayTeam, false);
    mHomeStripes = score->Get("HOMESTRIPES", true)->AsShapeList();
    mHomeStripes->SelectTeam(homeTeam, false);
    mAwayStripes = score->Get("AWAYSTRIPES", true)->AsShapeList();
    mAwayStripes->SelectTeam(awayTeam, false);
    cFEGroup* options;
    if ((homeTeam == majorTeam || isHost == 1) && !database->GetTeamLevel(homeTeam)
        && cFESettings::Get()->IsOwner() == 1 && !cSeason::Get()->IsSpringTraining()) {
        Get("OPTIONS", false)->SetVisible(false);
        options = Get("OWNEROPTIONS", false)->AsGroup();
        options->SetVisible(true);
    } else {
        Get("OWNEROPTIONS", false)->SetVisible(false);
        options = Get("OPTIONS", false)->AsGroup();
        options->SetVisible(true);
    }
    mResultsOption = options->Get("RESULTSOPTION", true)->AsGridGroup();
    mSimProg = (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
    ShowResult();
}

// Stops loading pictures.
void cFEFResults::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Goes to the screen the selected button is named after. ADVANCE ends the game for the season
// first and does what is left to do after it; in the manager mode there is no season, and it quits.
bool cFEFResults::OnAccept(int pad) {
    cBackend* game = lbl_806192E0->GetGame(0);
    cDatabaseTableManager* database = lbl_8061930C;
    cSeason* season = cSeason::Get();
    cFEScreenName name;
    if (cFESettings::Get()->IsManagerMode()) {
        const char* command =
            mResultsOption->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
        if (!strcmp(command, "ADVANCE")) {
            name = "QUIT";
            ClearSeason();
        } else {
            name = command;
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else {
        if (lbl_8061A48C)
            mResultsOption->SetColumn(mResultsOption->GetColumnCount() - 1);
        const char* command =
            mResultsOption->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
        if (!strcmp(command, "ADVANCE")) {
            int seasonGame = game->mConditions->mSeasonGame;
            int level = database->GetTeamLevel(game->mGame.GetState()->GetTeam(TEAM_HOME)->GetTeamID());
            if (!database->IsGamePlayed(seasonGame, level))
                season->FinishGame();
            mSimProg->Unk804707B8(0);
            mSimProg->SetEndCallback(OnSimulationDone);
        } else {
            name = command;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
    return true;
}

// Once the work after the game is done the season plays on: to the end of the day after the user's
// last game of the day, or else up to the next one. When that run is over too, or was stopped, the
// screen is left: for the choice of the next game while games of the user are left on the day, for
// the end of the season once that is over in a dynasty, or else for the screen that the options are
// named after.
void cFEFResults::OnSimulationDone(int cancelled, int value) {
    cFEFResults* screen = (cFEFResults*)cFEManager::Get()->FindScreen("FRESULTS");
    cFEScreenData* data = &cFESettings::Get()->mData;
    int gamesLeft = data->mGamesToPlay;
    if (!value) {
        cFENotifiedSimProg* progress =
            (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
        progress->SetEndCallback(OnSimulationDone);
        if (gamesLeft == 1) {
            data->mGamesToPlay = 0;
            progress->PlayNextGame(0, 1, 3, 1);
        } else {
            data->mGamesToPlay = gamesLeft - 1;
            progress->PlaySchedule(0, 1, 2, 1);
        }
    } else {
        cFEScreenName name;
        if (gamesLeft > 0)
            name = "ADV_PSM";
        else if (cSeason::Get()->IsRegularSeasonOver() && cFESettings::Get()->IsDynasty())
            name = "SEASONEND";
        else
            name = screen->mResultsOption->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// Moves left in the menu.
bool cFEFResults::OnLeft(int pad) {
    mResultsOption->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEFResults::OnLeftReleased(int pad) {
    mResultsOption->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEFResults::OnRight(int pad) {
    mResultsOption->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEFResults::OnRightReleased(int pad) {
    mResultsOption->OnRightReleased();
    return true;
}

// The pointer runs the selected command.
bool cFEFResults::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mResultsOption)
        OnAccept(GetId());
    return true;
}

// Writes the runs of both teams.
void cFEFResults::ShowScore() {
    char text[16];
    cBackend* game = lbl_806192E0->GetGame(0);
    cFEText* home = GetPath("TEAMSCORE/HOMESCORE")->AsText();
    cFEText* away = GetPath("TEAMSCORE/AWAYSCORE")->AsText();
    home->SetVisible(true);
    away->SetVisible(true);
    sprintf(text, "%d", game->mGame.GetState()->GetTeam(TEAM_HOME)->GetRuns());
    home->SetText(text);
    sprintf(text, "%d", game->mGame.GetState()->GetTeam(TEAM_AWAY)->GetRuns());
    away->SetText(text);
}

// The pitcher of a team who won the game, lost it or got the save, or 0 when there is none.
unsigned int cFEFResults::FindPitcher(int side, int decision) {
    cInGameTeam* team = lbl_806192E0->GetGame(0)->mGame.GetState()->GetTeam(side);
    int count = team->mPitchersUsedCount;
    for (int i = 0; i < count; i++) {
        unsigned int pitcher = team->GetPitcherUsed(i);
        int row = team->FindRosterIndex(pitcher, 1);
        if (team->GetPitchingStat(PITCHING_WINS, row, STATS_THIS_GAME)) {
            if (decision == DECISION_WIN)
                return pitcher;
        } else if (team->GetPitchingStat(PITCHING_LOSSES, row, STATS_THIS_GAME)) {
            if (decision == DECISION_LOSS)
                return pitcher;
        }
        if (team->GetPitchingStat(PITCHING_SAVES, row, STATS_THIS_GAME) && decision == DECISION_SAVE)
            return pitcher;
    }
    return 0;
}

// Whether a team won the game.
int cFEFResults::DidWin(int side) {
    int awayRuns = lbl_806192E0->GetGame(0)->mGame.GetState()->GetTeam(TEAM_AWAY)->GetRuns();
    int homeRuns = lbl_806192E0->GetGame(0)->mGame.GetState()->GetTeam(TEAM_HOME)->GetRuns();
    int hasAwayWon = awayRuns > homeRuns;
    if (side == TEAM_AWAY && hasAwayWon || side == TEAM_HOME && !hasAwayWon)
        return 1;
    return 0;
}

// Shows the pitcher of a team who won or lost the game with his face and his record, and the one
// who got the save with how many he has. In the franchise modes the figures show, but not for the
// all-star game.
void cFEFResults::ShowPitchers(int side) {
    unsigned short text[100];
    unsigned short name[100];
    unsigned short format[20];
    cFEText* decision;
    cFEText* pitcherName;
    cFEShape* face;
    cFEGroup* group;
    cFEGroup* pitchers = GetPath("TEAMSCORE/WINNLOSEPITCHER")->AsGroup();
    pitchers->SetVisible(true);
    if (side == TEAM_AWAY) {
        group = pitchers->Get("AWAY", true)->AsGroup();
        decision = GetPath("PLAYERSBAR/LEFTPLAYER/POSITION")->AsText();
        pitcherName = GetPath("PLAYERSBAR/LEFTPLAYER/PLAYERNAME")->AsText();
        face = GetPath("PLAYERSBAR/LEFTPLAYER/FACE")->AsShape();
    } else {
        group = pitchers->Get("HOME", true)->AsGroup();
        decision = GetPath("PLAYERSBAR/RIGHTPLAYER/POSITION")->AsText();
        pitcherName = GetPath("PLAYERSBAR/RIGHTPLAYER/PLAYERNAME")->AsText();
        face = GetPath("PLAYERSBAR/RIGHTPLAYER/FACE")->AsShape();
    }
    cFEText* saveLabel = group->Get("SVLABEL", true)->AsText();
    cFEText* saveName = group->Get("SVNAME", true)->AsText();
    unsigned int pitcher;
    if (DidWin(side)) {
        decision->SetTextId(6576);
        pitcher = FindPitcher(side, DECISION_WIN);
        if (mTeam == lbl_806192E0->GetGame(0)->mGame.GetState()->GetTeam(side)->GetTeamID())
            GetPath("TEAMSCORE/WINLOSS")->AsTextList()->SetTextId(6080);
        else
            GetPath("TEAMSCORE/WINLOSS")->AsTextList()->SetTextId(6017);
    } else {
        decision->SetTextId(6577);
        pitcher = FindPitcher(side, DECISION_LOSS);
    }
    cInGameTeam* team = lbl_806192E0->GetGame(0)->mGame.GetState()->GetTeam(side);
    cSeason* season = cSeason::Get();
    int row = team->FindRosterIndex(pitcher, 1);
    int wins = team->GetSeasonPitchingStat(PITCHING_WINS, row);
    int losses = team->GetSeasonPitchingStat(PITCHING_LOSSES, row);
    int allStarGame = season->mCalendar->FindAllStarGame(kTeamLevelMajor);
    if (cFESettings::Get()->IsFranchise() == 1 && allStarGame != mGame)
        USTR_frombytes(format, (const unsigned char*)"%s (%d-%d)");
    else
        USTR_frombytes(format, (const unsigned char*)"%s");
    FormatPlayerName(name, pitcher, FENAME_INITIAL | FENAME_DROP_FIRST);
    USTR_sprintf(text, format, name, wins, losses);
    pitcherName->SetText(text);
    cOnDemandManager::Get()->LoadFaceByKey(face, pitcher);
    unsigned int saver = FindPitcher(side, DECISION_SAVE);
    if (saver) {
        saveLabel->SetVisible(true);
        saveName->SetVisible(true);
        row = team->FindRosterIndex(saver, 1);
        int saves = team->GetSeasonPitchingStat(PITCHING_SAVES, row);
        if (cFESettings::Get()->IsFranchise() && allStarGame != mGame)
            USTR_frombytes(format, (const unsigned char*)"%s (%d)");
        else
            USTR_frombytes(format, (const unsigned char*)"%s");
        FormatPlayerName(name, saver, FENAME_INITIAL);
        USTR_sprintf(text, format, name, saves);
        saveName->SetText(text);
    } else {
        saveLabel->SetVisible(false);
        saveName->SetVisible(false);
    }
}

// Shows the winning and the losing pitcher with their lines, and the score, and books the game for
// the owner.
void cFEFResults::ShowResult() {
    cInGameState* game = lbl_806192E0->GetGame(0)->mGame.GetState();
    cInGameTeam* home = game->GetTeam(TEAM_HOME);
    cInGameTeam* away = game->GetTeam(TEAM_AWAY);
    unsigned int homePitcher;
    unsigned int awayPitcher;
    if (DidWin(TEAM_AWAY)) {
        awayPitcher = FindPitcher(TEAM_AWAY, DECISION_WIN);
        homePitcher = FindPitcher(TEAM_HOME, DECISION_LOSS);
    } else {
        homePitcher = FindPitcher(TEAM_HOME, DECISION_WIN);
        awayPitcher = FindPitcher(TEAM_AWAY, DECISION_LOSS);
    }
    cFEGroup* left = Get("LEFTPLAYER", true)->AsGroup();
    cFEGroup* right = Get("RIGHTPLAYER", true)->AsGroup();
    ShowPitcherName(left, away, awayPitcher);
    ShowPitcherName(right, home, homePitcher);
    ShowPitchingLine(left, away, awayPitcher);
    ShowPitchingLine(right, home, homePitcher);
    ShowPitchers(TEAM_AWAY);
    ShowPitchers(TEAM_HOME);
    ShowScore();
    lbl_8061930C->GetOwnerFinances()->RecordGame();
}

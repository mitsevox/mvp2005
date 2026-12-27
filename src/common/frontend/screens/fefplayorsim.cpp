#include "common/frontend/screens/fefplayorsim.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>
#include <string.h>

// Starts with nothing looked up or chosen.
cFEFPlayOrSim::cFEFPlayOrSim(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMeterWidth = 0;
    mGame = -1;
    mTeam = 0;
    mLevel = 4;
    mController = -1;
}

// Has nothing of its own to find in the layout.
void cFEFPlayOrSim::Init() {
    cFEMenuScreen::Init();
}

// Shows the game that is next: both teams with their ratings and their starting pitchers. On the
// day of the all-star game the user's club gives way to the all-star team of its league. After the
// user took a hand in a simulated game the rest of it is simulated here.
void cFEFPlayOrSim::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFEMoviePlayer::Get()->Pause(1, 1);
    cInGameState* game = gGameStore->GetGame(0)->mGame.GetState();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    cInGameTeam* home = game->GetTeam(TEAM_HOME);
    cInGameTeam* away = game->GetTeam(TEAM_AWAY);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    mLevel = cFESettings::Get()->mData.mTeamLevel;
    mTeam = cFESettings::Get()->mData.GetLevelTeam();
    if (mLevel == kTeamLevelMajor
        && calendar->HasAllStarGame(cSeason::Get()->GetCurrentDay(), kTeamLevelMajor)) {
        cDatabaseTableManager* database = gDatabase;
        GetPath("TEAMSCORE/HOMEMETER")->AsGroup()->SetVisible(false);
        GetPath("TEAMSCORE/AWAYMETER")->AsGroup()->SetVisible(false);
        int league = database->ReadLookupIntByKey(TEAM_LEAGUE, mTeam);
        mTeam = GetAllStarTeam(league);
        mGame = calendar->FindAllStarGame(GetLeagueLevel(league));
    } else {
        mGame = cFESettings::Get()->mData.mUnk608;
    }
    ReadMeterWidth();
    ShowTeams();
    cOnDemandManager::Get()->SetFileLimit(9);
    GetPath("PORTRAITS/PORTRAITLEFT/STARTERFACE")->SetVisible(false);
    GetPath("PORTRAITS/PORTRAITRIGHT/STARTERFACE")->SetVisible(false);
    unsigned int homeTeam = home->GetTeamID();
    unsigned int awayTeam = away->GetTeamID();
    cOnDemandManager::Get()->LoadFaceByKey(GetPath("PORTRAITS/PORTRAITLEFT/STARTERFACE")->AsShape(),
                                           away->GetPlayerAtPosition(POSITION_PITCHER));
    cOnDemandManager::Get()->LoadFaceByKey(GetPath("PORTRAITS/PORTRAITRIGHT/STARTERFACE")->AsShape(),
                                           home->GetPlayerAtPosition(POSITION_PITCHER));
    GetPath("PORTRAITS/PLAYERFRAME/AWAYLOGOSFADE")->AsShapeList()->SelectTeam(awayTeam, false);
    GetPath("PORTRAITS/PLAYERFRAME/HOMELOGOSFADE")->AsShapeList()->SelectTeam(homeTeam, false);
    if (cFESettings::Get()->mStamp == FE_STAMP_SIM_RESUME_AFTER_INTERVENE)
        cSeason::Get()->SetUpSimulator();
}

// Stops loading the faces. The team of the user gets the controller that chose, the other none.
void cFEFPlayOrSim::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
    cBackend* game = gGameStore->GetGame(0);
    cGameSettings* settings = game->GetSettings();
    int userSide = game->mGame.GetState()->GetTeam(TEAM_AWAY)->GetTeamID() == mTeam;
    settings->SetController(!userSide, -1);
    settings->SetController(userSide, mController);
}

// Remembers how wide the bar of the team ratings is when it is full.
void cFEFPlayOrSim::ReadMeterWidth() {
    mMeterWidth = Get("TEAMSCORE", true)
                      ->AsGroup()
                      ->Get("AWAYMETER", true)
                      ->AsGroup()
                      ->Get("METERBAR", true)
                      ->AsShape()
                      ->mWidth;
}

// Has nothing of its own to do each frame.
void cFEFPlayOrSim::Update() {
    cFEMenuScreen::Update();
}

// Shows both teams of the game.
void cFEFPlayOrSim::ShowTeams() {
    ShowAwayTeam();
    ShowHomeTeam();
}

// The visitors.
void cFEFPlayOrSim::ShowAwayTeam() {
    ShowTeam(gGameStore->GetGame(0)->mGame.GetState()->GetTeam(TEAM_AWAY), "AWAY");
}

// The home team.
void cFEFPlayOrSim::ShowHomeTeam() {
    ShowTeam(gGameStore->GetGame(0)->mGame.GetState()->GetTeam(TEAM_HOME), "HOME");
}

// Shows a team on its side: its starting pitcher with his earned run average, his record and how
// fresh he is, and the team's name, logo, ratings and record.
void cFEFPlayOrSim::ShowTeam(cInGameTeam* team, const char* side) {
    char text[400];
    unsigned short name[400];
    unsigned char row = team->mLineup.mPositions[POSITION_PITCHER];
    unsigned int key = team->GetTeamID();
    unsigned int pitcher = team->GetPlayerAtPosition(POSITION_PITCHER);
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    cFEGroup* score = Get("TEAMSCORE", true)->AsGroup();
    sprintf(text, "%sTEXT", side);
    cFEGroup* group = Get(text, true)->AsGroup();
    float average = team->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, row, STATS_THIS_YEAR);
    FormatEarnedRunAverage(text, average);
    group->Get("ERAVAL", true)->AsText()->SetText(text);
    int wins = team->GetPitchingStat(PITCHING_WINS, row, STATS_THIS_YEAR);
    int losses = team->GetPitchingStat(PITCHING_LOSSES, row, STATS_THIS_YEAR);
    sprintf(text, "%d-%d", wins, losses);
    group->Get("NUMBER", true)->AsText()->SetText(text);
    float stamina = (float)team->GetPitcherRating(PITCHATTRIB_CURRENT_STAMINA_NL, row)
        / (float)team->GetPitcherRating(PITCHATTRIB_STAMINA, row);
    sprintf(text, "%sMETER2", side);
    cFEElement* bar = score->Get(text, true)->AsGroup()->Get("METERBAR", true);
    SetMeterBarValue(bar, bar->mWidth, stamina);
    FormatPlayerName(name, pitcher, FENAME_INITIAL);
    group->Get("PLAYERNAME", true)->AsText()->SetText(name);
    sprintf(text, "%sLOGOS", side);
    score->Get(text, true)->AsShapeList()->SelectTeam(key, false);
    sprintf(text, "%sSTRIPES", side);
    score->Get(text, true)->AsShapeList()->SelectTeam(key, false);
    sprintf(text, "%sTEAMNAME", side);
    score->Get(text, true)->AsTextList()->SelectTeam(key, false);
    if (!calendar->HasAllStarGame(cSeason::Get()->GetCurrentDay(), kTeamLevelMajor)) {
        const float full = 1.0f;
        sprintf(text, "%sMETER", side);
        SetMeterBarValue(score->Get(text, true)->AsGroup()->Get("METERBAR", true), mMeterWidth, full);
    }
    sprintf(text, "RATINGS%s", side);
    ShowRatings(team, Get(text, true)->AsGroup());
    int teamWins = (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_WINS, 0);
    int teamLosses = (int)team->mTeamRecord.ReadFloat(TEAM_RECORD_LOSSES, 0);
    sprintf(text, "%sSCORE", side);
    cFEText* record = Get(text, true)->AsGroup()->Get("NUMBER", true)->AsText();
    sprintf(text, "%d-%d", teamWins, teamLosses);
    record->SetText(text);
}

// Shows how good a team is.
void cFEFPlayOrSim::ShowRatings(cInGameTeam* team, cFEGroup* group) {
    DatabaseTeamRatings ratings;
    ratings.Load(mLevel);
    ShowTeamRatings(group, &ratings, team->GetTeamID(), 0);
}

// Takes the button and does nothing with it.
bool cFEFPlayOrSim::OnBack(int pad) {
    return true;
}

// Goes on as the selected button says. With MANAGE the controller that chose gets the user's team,
// and the other team has none.
bool cFEFPlayOrSim::OnAccept(int pad) {
    const char* command =
        Get("CELL", true)->AsGridGroup()->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    if (!strcmp(command, "MANAGE")) {
        cDatabaseTableManager* database = gDatabase;
        unsigned int organization = database->GetLabelRowWord(0);
        cBackend* game = gGameStore->GetGame(0);
        unsigned int homeTeam = game->mGame.GetState()->GetTeam(TEAM_HOME)->GetTeamID();
        if (game->IsSeasonAllStarGame() == 1) {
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
    }
    mController = pad;
    cFEScreenName name;
    name = command;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// The three buttons PLAY, SIM and MANAGE work as if the accept button was pressed.
bool cFEFPlayOrSim::OnClick(cFEElement* element) {
    if (!strcmp(element->mName, "PLAY") || !strcmp(element->mName, "SIM") ||
        !strcmp(element->mName, "MANAGE")) {
        OnAccept(0);
        return true;
    }
    return false;
}

// Left moves the selection in the menu.
bool cFEFPlayOrSim::OnLeft(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go.
bool cFEFPlayOrSim::OnLeftReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Right moves the selection in the menu.
bool cFEFPlayOrSim::OnRight(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go.
bool cFEFPlayOrSim::OnRightReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Works like the accept button.
bool cFEFPlayOrSim::OnAutoAdvance(int pad) {
    OnAccept(pad);
    return true;
}

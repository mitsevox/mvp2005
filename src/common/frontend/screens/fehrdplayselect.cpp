#include "common/frontend/screens/fehrdplayselect.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/playerlists.h"
#include "common/database/playersort.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "common/frontend/screens/festadium.h"

#include <stdlib.h>
#include <string.h>

// The names of the difficulties, which nothing reads.
static const char* sDifficultyNames[] = {"ROOKIE", "PRO", "ALLSTAR", "MVP"};

// Gives each side its four panels.
cFEHrdPlaySelect::cFEHrdPlaySelect(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFETwoTeamScreen(name, visible, enabled, x, y, width, height, layer),
      mAwayTeam(name, visible, enabled, x, y, width, height, layer),
      mHomeTeam(name, visible, enabled, x, y, width, height, layer),
      mAwayPlayers(name, visible, enabled, x, y, width, height, layer),
      mHomePlayers(name, visible, enabled, x, y, width, height, layer),
      mAwayJersey(name, visible, enabled, x, y, width, height, layer),
      mHomeJersey(name, visible, enabled, x, y, width, height, layer),
      mAwayDifficulty(name, visible, enabled, x, y, width, height, layer),
      mHomeDifficulty(name, visible, enabled, x, y, width, height, layer)
{
    mAwayPanels.Add(&mAwayTeam);
    mHomePanels.Add(&mHomeTeam);
    mAwayPanels.Add(&mAwayPlayers);
    mHomePanels.Add(&mHomePlayers);
    mAwayPanels.Add(&mAwayJersey);
    mHomePanels.Add(&mHomeJersey);
    mAwayPanels.Add(&mAwayDifficulty);
    mHomePanels.Add(&mHomeDifficulty);
    cOnDemandManager::Get()->SetFileLimit(9);
}

// The panels go with the screen.
cFEHrdPlaySelect::~cFEHrdPlaySelect()
{
}

// Rates the clubs of the majors. The first user starts on the home side, alone.
void cFEHrdPlaySelect::Init()
{
    mRatings.Load(kTeamLevelMajor);
    cFETwoTeamScreen::Init();
    mAwayPanels.SetController(-1);
    mHomePanels.SetController(0);
}

// A new game starts without profiles but for the user's own. The title is the one of the minigame,
// and the derby shows how many swings there are.
void cFEHrdPlaySelect::OnEnter()
{
    cFETwoTeamScreen::OnEnter();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        cDatabaseTableManager* manager = gDatabase;
        for (int i = 0; i < 4; ++i)
            manager->SetControllerProfile(i, -1);
        manager->SetControllerProfile(mHomePanels.GetController(), manager->GetSelectedStoredRow());
    }
    cFEMoviePlayer::Get()->Pause(1, 1);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(PANEL_COMMAND_FORWARD);
    navBar->AddBack(PANEL_COMMAND_BACK);
    navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
    cFEGroup* titleGroup = Get("TITLE", true)->AsGroup();
    cFEText* title = titleGroup->Get("TITLE", true)->AsText();
    cFEShape* underscore = titleGroup->Get("UNDERSCORE", true)->AsShape();
    cFEGroup* homeRuns = Get("HRS", true)->AsGroup();
    homeRuns->SetVisible(false);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_PITCHERSHOWDOWN) {
        title->SetTextId(705);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_HOMERUNSHOWDOWN) {
        title->SetTextId(704);
        homeRuns->SetVisible(true);
        navBar->Add(2, 15525, 0);
    } else {
        title->SetTextId(706);
    }
    PlaceTitle(title, underscore);
    if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        ShowProfile(TEAM_AWAY, 1);
        ShowProfile(TEAM_HOME, 1);
    }
    mAwayPanels.GoToFirst();
    mHomePanels.GoToFirst();
}

// The bar offers to go on only while no jersey is locked. The buttons for a profile and for a
// random pick go while the only user has the popup for the profiles open, and every button but the
// one back goes when no side has a user.
void cFEHrdPlaySelect::Update()
{
    cFETwoTeamScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    if ((mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
        && (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)) {
        navBar->Remove(0);
        navBar->Remove(2);
        navBar->Remove(3);
    } else {
        navBar->AddBack(PANEL_COMMAND_BACK);
        if (mAwayPanels.GetCurrent() == &mAwayJersey || mHomePanels.GetCurrent() == &mHomeJersey) {
            if (mAwayPanels.GetCurrent()->IsAllowed() && mHomePanels.GetCurrent()->IsAllowed())
                navBar->AddAccept(PANEL_COMMAND_FORWARD);
        } else {
            navBar->AddAccept(PANEL_COMMAND_FORWARD);
        }
        if (!cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_DISALLOW_TEAM_CHANGE)
            && !cFESettings::Get()->IsFranchise()) {
            cFEScreen* popup = cFEManager::Get()->FindScreen("USERPROFPOPUP");
            if (popup->Get("HOMETEAM", true)->IsVisible()
                    && (mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
                || popup->Get("AWAYTEAM", true)->IsVisible()
                    && (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)) {
                navBar->Remove(2);
                navBar->Remove(3);
            } else {
                navBar->Add(2, 15525, 0);
                navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
            }
        }
    }
    ShowProfile(TEAM_HOME, 0);
    ShowProfile(TEAM_AWAY, 0);
}

// Hands both clubs with their players, pitchers and chosen jerseys to the minigame, and goes on to
// it. It is played in the home club's park at a time of day drawn at random. A side without a
// controller plays at the other side's difficulty.
void cFEHrdPlaySelect::OnConfirm()
{
    cBackend* awayGame = gGameStore->mGames[0];
    cBackend* homeGame = gGameStore->mGames[1];
    cGameSettings* awaySettings = awayGame->mSettings;
    cGameSettings* homeSettings = homeGame->mSettings;
    cDatabaseTableManager* database = gDatabase;
    cPlayerList<40> players;
    unsigned int homeTeam = mHomeTeam.GetTeam();
    unsigned int awayTeam = mAwayTeam.GetTeam();
    int homeID = cFESettings::FindTeam(homeTeam);
    int awayID = cFESettings::FindTeam(awayTeam);
    if (awaySettings->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN
        || awaySettings->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL) {
        ListPitchers(&players, homeTeam);
        SortByPitchingSplit(players, PITCHING_STRIKEOUTS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    } else {
        ListTeamPlayers(&players, homeTeam);
        SortByBattingSplit(players, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    }
    cFEGridGroup* homeGrid = Get("HOMEPLAYERS", true)->AsGridGroup();
    int homePlayer = players[homeGrid->GetRow() - 1];
    if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN) {
        ListPitchers(&players, awayTeam);
        SortByPitchingSplit(players, PITCHING_STRIKEOUTS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    } else {
        ListTeamPlayers(&players, awayTeam);
        SortByBattingSplit(players, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    }
    int homePitcher = 0;
    int awayPitcher = 0;
    cFEGridGroup* awayGrid = Get("AWAYPLAYERS", true)->AsGridGroup();
    int awayPlayer = players[awayGrid->GetRow() - 1];
    cFESettings::Get()->mData.mUnk538 = homePlayer;
    cFESettings::Get()->mData.mUnk534 = awayPlayer;
    cFESettings::Get()->GetData()->mUnk540 = homeGrid->GetRow();
    cFESettings::Get()->GetData()->mUnk53C = awayGrid->GetRow();
    if (awaySettings->mSceneType == kSceneTypeHomeRunShowdown) {
        homePitcher = FindPitcher(homeTeam, database, homePlayer, &players);
        // EA's slip: this pitcher is chosen for the home club's batter, but throws to awayPlayer.
        awayPitcher = FindPitcher(awayTeam, database, homePlayer, &players);
    } else if (awaySettings->mSceneType == kSceneTypePitcherShowdown) {
        homePitcher = homePlayer;
        awayPitcher = awayPlayer;
    } else if (awaySettings->mSceneType == kSceneTypeDuel) {
        homePitcher = homePlayer;
        awayPitcher = FindPitcher(awayTeam, database, homePlayer, &players);
    }
    cFESettings::Get()->mData.mUnk548 = homePitcher;
    cFESettings::Get()->mData.mUnk544 = awayPitcher;
    awayGame->Reset();
    homeGame->Reset();
    if (awaySettings->mSceneType == kSceneTypeHomeRunShowdown) {
        awayGame->mGame.mState->SetupMatchup(awayTeam, awayPitcher, awayPlayer);
        homeGame->mGame.mState->SetupMatchup(homeTeam, homePitcher, homePlayer);
    } else if (awaySettings->mSceneType == kSceneTypePitcherShowdown) {
        awayGame->mGame.mState->SetupPitcher(awayTeam, awayPitcher);
        homeGame->mGame.mState->SetupPitcher(homeTeam, homePitcher);
    }
    char homePicture[16];
    cFEShapeList* homeJersey = GetPath("HOMETEAM/HOMEJERSEY/SG/HOMEJERSEY")->AsShapeList();
    int homeIndex = homeJersey->GetIndex();
    strcpy(homePicture, homeJersey->GetTextureAt(homeIndex));
    TextureSetSource homeUniform(homeID, 0);
    if (!strcmp(homePicture, "unis"))
        homeUniform.mVariantKey = 0;
    else
        homeUniform.SetVariantLetter(homePicture[3]);
    homeSettings->mUniforms[TEAM_HOME] = homeUniform;
    cFESettings::Get()->mData.mUnk530 = homeIndex;
    char awayPicture[16];
    cFEShapeList* awayJersey = GetPath("AWAYTEAM/AWAYJERSEY/SG/AWAYJERSEY")->AsShapeList();
    int awayIndex = awayJersey->GetIndex();
    strcpy(awayPicture, awayJersey->GetTextureAt(awayIndex));
    TextureSetSource awayUniform(awayID, 0);
    if (!strcmp(awayPicture, "unis"))
        awayUniform.mVariantKey = 0;
    else
        awayUniform.SetVariantLetter(awayPicture[3]);
    awaySettings->mUniforms[TEAM_AWAY] = awayUniform;
    cFESettings::Get()->mData.mUnk52C = awayIndex;
    int park = GetTeamBallpark(homeID);
    int timeOfDay = GetRandom(3);
    int stadium = GetStadium(park, timeOfDay);
    int climate = gDatabase->ReadLookupIntByKey(TEAM_CLIMATEZONE, homeTeam);
    cBackend* game = gGameStore->mGames[0];
    game->mConditions->mClimate = climate;
    game->mConditions->SetStadium(stadium);
    game->SetTimeOfDay(timeOfDay);
    game->mConditions->mWindSpeed = GetBallparkWindSpeed(park);
    game->mConditions->mWindDirection = GetBallparkWindDirection(park);
    int awayRow = Get("AWAYDIFFICULTY", true)->AsGridGroup()->GetRow();
    int homeRow = Get("HOMEDIFFICULTY", true)->AsGridGroup()->GetRow();
    int awayDifficulty = DIFFICULTY_ROOKIE;
    int homeDifficulty = DIFFICULTY_ROOKIE;
    switch (awayRow) {
    case 0:
        awayDifficulty = DIFFICULTY_ROOKIE;
        break;
    case 1:
        awayDifficulty = DIFFICULTY_PRO;
        break;
    case 2:
        awayDifficulty = DIFFICULTY_ALLSTAR;
        break;
    case 3:
        awayDifficulty = DIFFICULTY_MVP;
        break;
    }
    switch (homeRow) {
    case 0:
        homeDifficulty = DIFFICULTY_ROOKIE;
        break;
    case 1:
        homeDifficulty = DIFFICULTY_PRO;
        break;
    case 2:
        homeDifficulty = DIFFICULTY_ALLSTAR;
        break;
    case 3:
        homeDifficulty = DIFFICULTY_MVP;
        break;
    }
    if (mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
        awaySettings->SetDifficulty(TEAM_AWAY, homeDifficulty);
    else
        awaySettings->SetDifficulty(TEAM_AWAY, awayDifficulty);
    if (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)
        homeSettings->SetDifficulty(TEAM_HOME, awayDifficulty);
    else
        homeSettings->SetDifficulty(TEAM_HOME, homeDifficulty);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_PITCHERSHOWDOWN) {
        cFEScreenName name;
        name = "ADV_PSHOW";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_BATTERPITCHERDUEL) {
        cFEScreenName name;
        name = "ADV_BPD";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
}

// The game takes the controllers of the two sides at once.
void cFEHrdPlaySelect::StoreControllers()
{
    cFEControllerSelect* select =
        (cFEControllerSelect*)cFEManager::Get()->GetScreen("CNTRLSELECT");
    if (select) {
        cGameSettings* settings = gGameStore->mGames[0]->mSettings;
        settings->SetController(TEAM_AWAY, select->FindController(TEAM_AWAY));
        settings->SetController(TEAM_HOME, select->FindController(TEAM_HOME));
        OnControllersStored();
    }
}

// Picks who throws to a batter: the first pitcher of the club's list who throws with the other hand
// than the batter bats with, or else any of its five starters. The list goes by the home
// runs that the players hit. The one by strikeouts for the pitcher showdown is never asked for:
// there the chosen players pitch themselves.
unsigned int cFEHrdPlaySelect::FindPitcher(unsigned int team, cDatabaseTableManager* database,
                                           unsigned int batter, cPickList<int>* players)
{
    int bats = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, batter);
    if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN) {
        ListPitchers(players, team);
        SortByPitchingSplit(*players, PITCHING_STRIKEOUTS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    } else {
        ListTeamPlayers(players, team);
        SortByBattingSplit(*players, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    }
    bool isFound = false;
    players->First();
    for (unsigned int i = 1; i < players->GetCount() + 1; i++, players->GoToNext()) {
        unsigned int player = players->Get();
        if (player == batter || !database->IsPitcher(player)
            || database->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player) == bats)
            continue;
        isFound = true;
        break;
    }
    return isFound ? players->Get() : database->GetStarter(team, rand() % 5);
}

// Stops the pictures that are still on their way.
void cFEHrdPlaySelect::OnExit()
{
    cFETwoTeamScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

#include "common/frontend/screens/feteamselect.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "common/frontend/screens/fesmartoptions.h"
#include "common/frontend/screens/feunpluggedctrl.h"

void fn_8055AC44(DatabaseTeamRatings* ratings, int level);
extern "C" void fn_8007DA8C(cDatabaseTableManager* manager, int controller, int row);
// The lineups that the clubs of a game start with, by who pitches for the other club.
void fn_80078E10(const cDatabaseTableManager* manager, unsigned int away, unsigned int home,
                 int unk3, int* awayLineup, int* homeLineup);
// Starts a season for the manager mode with a game of two clubs.
void SetUpGame(unsigned int home, unsigned int away, int homeController, int awayController);
// Puts some of the options where they belong for the difficulty of the game.
extern "C" void fn_800E63A4(cGameSettings* settings);
// The park of a club.
extern "C" int fn_80075D80(int team);
// The park of an all-star game by its year.
extern "C" int fn_80075CC0(int year);
// A park at a time of the day.
extern "C" int fn_80076058(int park, int timeOfDay);
unsigned int fn_80075948(const cDatabaseTableManager* manager, unsigned int key);
// Two values of the weather of a park.
extern "C" int fn_8014013C(int park);
extern "C" int fn_8014014C(int park);

// Gives each side the panels its kind of game needs.
cFETeamSelect::cFETeamSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFETwoTeamScreen(name, visible, enabled, x, y, width, height, layer),
      mAwayTeam(name, visible, enabled, x, y, width, height, layer),
      mHomeTeam(name, visible, enabled, x, y, width, height, layer),
      mAwayJersey(name, visible, enabled, x, y, width, height, layer),
      mHomeJersey(name, visible, enabled, x, y, width, height, layer),
      mAwayDifficulty(name, visible, enabled, x, y, width, height, layer),
      mHomeDifficulty(name, visible, enabled, x, y, width, height, layer)
{
    mCanChangeTeams = 1;
    mAwayPanels.Add(&mAwayTeam);
    mHomePanels.Add(&mHomeTeam);
    if (!cFESettings::Get()->IsManagerMode()) {
        mAwayPanels.Add(&mAwayJersey);
        mHomePanels.Add(&mHomeJersey);
        if (!cFESettings::Get()->IsFranchise()) {
            mAwayPanels.Add(&mAwayDifficulty);
            mHomePanels.Add(&mHomeDifficulty);
        }
    }
    cOnDemandManager::Get()->SetFileLimit(9);
}

// The panels go with the screen.
cFETeamSelect::~cFETeamSelect()
{
}

// Rates the clubs of the majors.
void cFETeamSelect::Init()
{
    fn_8055AC44(&mRatings, 0);
    cFETwoTeamScreen::Init();
}

// A new game starts without profiles but for the user's own, and the manager mode with the clubs of
// the game before.
void cFETeamSelect::OnEnter()
{
    cFETwoTeamScreen::OnEnter();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        cDatabaseTableManager* manager = lbl_8061930C;
        for (int i = 0; i < 4; ++i)
            fn_8007DA8C(manager, i, -1);
        fn_8007DA8C(manager, mHomePanels.GetController(), manager->GetSelectedStoredRow());
    }
    cFEMoviePlayer::Get()->Pause(1, 1);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(PANEL_COMMAND_FORWARD);
    navBar->AddBack(PANEL_COMMAND_BACK);
    bool isFixed = cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_DISALLOW_TEAM_CHANGE;
    mCanChangeTeams = !isFixed;
    if (mCanChangeTeams) {
        navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
        if (!cFESettings::Get()->IsFranchise())
            navBar->Add(2, 15525, 0);
    }
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        ShowProfile(TEAM_AWAY, 1);
        ShowProfile(TEAM_HOME, 1);
    }
    mAwayPanels.GoToFirst();
    mHomePanels.GoToFirst();
    if (cFESettings::Get()->IsManagerMode()) {
        unsigned int home = cFESettings::Get()->mData.mUnk550;
        unsigned int away = cFESettings::Get()->mData.mUnk554;
        if (home) {
            mHomeTeam.SetTeam(home);
            mHomeTeam.Open();
        }
        if (away) {
            mAwayTeam.SetTeam(away);
            mAwayTeam.Open();
        }
    }
    cFEUnpluggedCtrl* unplugged =
        (cFEUnpluggedCtrl*)cFEManager::Get()->FindScreen("UNPLUGGEDCTRL");
    if (unplugged)
        unplugged->SetWatching(false);
    cFEScreenAnim* anim = FindAnim("TEAMANIM");
    if (anim)
        anim->Start();
}

// The bar offers to go on only while no jersey is locked. A profile is for a side with a user, and
// nothing works without one.
void cFETeamSelect::Update()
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
        if (mCanChangeTeams && !cFESettings::Get()->IsFranchise()) {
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

// Hands the clubs to the kind of game that is played. The computer plays as hard as the user.
void cFETeamSelect::OnConfirm()
{
    cBackend* game = lbl_806192E0->mGames[0];
    unsigned int home = mHomeTeam.GetTeam();
    unsigned int away = mAwayTeam.GetTeam();
    cGameSettings* settings = game->mSettings;
    if (cFESettings::Get()->IsManagerMode() == 1) {
        cFEControllerSelect* select =
            (cFEControllerSelect*)cFEManager::Get()->GetScreen("CNTRLSELECT");
        int homeController = select->FindController(TEAM_HOME);
        int awayController = select->FindController(TEAM_AWAY);
        cFESettings::Get()->mData.mUnk550 = home;
        cFESettings::Get()->mData.mUnk554 = away;
        SetUpGame(home, away, homeController, awayController);
    } else if (cFESettings::Get()->IsPlayNow() == 1 || cFESettings::Get()->IsScenario() == 1
               || cFESettings::Get()->IsNetworkGame() == 1) {
        settings->mSceneType = kSceneTypeBaseball;
        int awayLineup;
        int homeLineup;
        fn_80078E10(lbl_8061930C, away, home, settings->mUnk2C, &awayLineup, &homeLineup);
        cTeamSetup homeSetup(home, homeLineup, REST_NOBODY, 0);
        cTeamSetup awaySetup(away, awayLineup, REST_NOBODY, 0);
        game->mGame.mState->Setup(&homeSetup, &awaySetup, 0, 0, 0.0f);
    } else if (cFESettings::Get()->IsExhibition() == 1) {
        settings->mSceneType = kSceneTypeBaseball;
        game->mGame.mState->SetTeams(home, away);
    }
    PlaceGame(game);
    if (mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
        settings->SetDifficulty(TEAM_AWAY, settings->GetDifficulty(TEAM_HOME));
    else if (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)
        settings->SetDifficulty(TEAM_HOME, settings->GetDifficulty(TEAM_AWAY));
    if (cFESettings::Get()->IsPlayNow() == 1 && !AreOptionsKept())
        fn_800E63A4(settings);
    if (cFESettings::Get()->IsPlayNow() == 1)
        game->OnStartOfGame();
}

// Stops the pictures that are still on their way.
void cFETeamSelect::OnExit()
{
    cFETwoTeamScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The manager mode needs a user on one of the sides at least, and says so.
void cFETeamSelect::OnNavBar(int command, int pad)
{
    if (cFESettings::Get()->IsManagerMode() && command == PANEL_COMMAND_FORWARD) {
        if (mAwayPanels.GetController() != 5 && mAwayPanels.GetController() != -1
            && mHomePanels.GetController() != 5 && mHomePanels.GetController() != -1) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(this, OnNoControllerAnswer, 0, 20384, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
            popup->Open();
        } else {
            cFETwoTeamScreen::OnNavBar(command, pad);
        }
    } else {
        cFETwoTeamScreen::OnNavBar(command, pad);
    }
}

// The home club has a park. A spring game is in one of two others, the all-star game goes round,
// and an owner has the park that was built. The weather goes with the city.
void cFETeamSelect::PlaceGame(cBackend* game)
{
    int introduction = 2;
    unsigned int home = game->mGame.mState->mTeams[TEAM_HOME].GetTeamID();
    int team = cFESettings::FindTeam(home);
    int park;
    if (cFESettings::Get()->IsFranchise() == 1 && cSeason::Get()->IsSpringTraining() == true) {
        park = 54;
        unsigned int organization = fn_80075948(lbl_8061930C, home);
        introduction = lbl_8061930C->ReadPayloadValueByKey(20, organization);
        if (introduction == 0)
            park = 53;
    } else if (game->IsSeasonAllStarGame() == 1) {
        PackedCalendarDate date;
        date = game->mConditions->mDate;
        park = fn_80075CC0(date.year);
        if (fn_80075D80(cFESettings::FindTeam(lbl_8061930C->ReadPayloadIntByKey(
                0, lbl_8061930C->GetLabelRowWord(0)))) == park)
            park = PARK_OWNER;
    } else if (cFESettings::Get()->IsOwner() == 1
               && home == lbl_8061930C->ReadPayloadIntByKey(0, lbl_8061930C->GetLabelRowWord(0))) {
        park = PARK_OWNER;
    } else {
        park = fn_80075D80(team);
    }
    int timeOfDay;
    if (cFESettings::Get()->IsPlayNow() == 1)
        timeOfDay = GetRandom(3);
    else
        timeOfDay = game->mConditions->mTimeOfDay;
    int stadium = fn_80076058(park, timeOfDay);
    game->mConditions->mClimate = lbl_8061930C->ReadLookupIntByKey(5, home);
    game->mConditions->SetStadium(stadium);
    game->SetTimeOfDay(timeOfDay);
    game->mConditions->mUnk30 = fn_8014013C(park);
    game->mConditions->mUnk34 = fn_8014014C(park);
    game->mConditions->mUnk1C = introduction;
}

// There is nothing to choose.
void cFETeamSelect::OnNoControllerAnswer(int choice, cFEMenuScreen* owner)
{
}

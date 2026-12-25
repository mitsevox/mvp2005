#include "common/frontend/screens/feminiplaysel.h"

#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/stadium.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/playerlists.h"
#include "common/database/playersort.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "realcore/realstd/ustr.h"

// Gives the user the panels. In a franchise the game is as hard as the franchise is.
cFEMiniPlaySel::cFEMiniPlaySel(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEOneTeamScreen(name, visible, enabled, x, y, width, height, layer),
      mTeam(name, visible, enabled, x, y, width, height, layer),
      mPlayers(name, visible, enabled, x, y, width, height, layer),
      mJersey(name, visible, enabled, x, y, width, height, layer),
      mDifficulty(name, visible, enabled, x, y, width, height, layer) {
    mPanels.Add(&mTeam);
    mPanels.Add(&mPlayers);
    mPanels.Add(&mJersey);
    if (!cFESettings::Get()->IsFranchise())
        mPanels.Add(&mDifficulty);
    cOnDemandManager::Get()->SetFileLimit(9);
}

// The panels go with the screen.
cFEMiniPlaySel::~cFEMiniPlaySel() {}

// Rates the clubs of the majors. A mode that starts over gives the first controller to the user. The
// bar opens on the page for the hitters or on the one for the pitchers.
void cFEMiniPlaySel::Init() {
    mRatings.Load(kTeamLevelMajor);
    cFEOneTeamScreen::Init();
    if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        mPanels.SetController(0);
        mPlayerInfoBar->SetController(0);
        lbl_806192E0->mGames[0]->mSettings->SetController(TEAM_AWAY, 0);
    }
    mPanels.SetController(mPanels.GetController());
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9311);
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING ||
             cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED)
        mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9310);
}

// The title is the one of the minigame. Outside a franchise the bar offers a random pick.
void cFEMiniPlaySel::OnEnter() {
    cFEOneTeamScreen::OnEnter();
    cFEMoviePlayer::Get()->Pause(1, 1);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(PANEL_COMMAND_FORWARD);
    navBar->AddBack(PANEL_COMMAND_BACK);
    navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
    cFEGroup* titleGroup = Get("TITLE", true)->AsGroup();
    cFEText* title = titleGroup->Get("TITLE", true)->AsText();
    cFEShape* underscore = titleGroup->Get("UNDERSCORE", true)->AsShape();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        title->SetTextId(272);
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING)
        title->SetTextId(273);
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED)
        title->SetTextId(281);
    if (!cFESettings::Get()->IsFranchise())
        navBar->Add(2, 15525, 0);
    PlaceTitle(title, underscore);
    ShowProfile(1);
    mPanels.GoToFirst();
}

// The bar offers to go on only while the jersey that shows is not locked, and nothing while there is
// no user. The random pick and the profiles are not for a franchise, nor for a user who has the
// profiles open; the random pick is only for the club.
void cFEMiniPlaySel::Update() {
    cFEOneTeamScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    if (mPanels.GetController() == 5 || mPanels.GetController() == -1) {
        navBar->Remove(0);
        navBar->Remove(2);
        navBar->Remove(3);
    } else {
        navBar->AddBack(PANEL_COMMAND_BACK);
        if (mPanels.GetCurrent() == &mJersey) {
            if (mPanels.GetCurrent()->IsAllowed())
                navBar->AddAccept(PANEL_COMMAND_FORWARD);
        } else {
            navBar->AddAccept(PANEL_COMMAND_FORWARD);
        }
        if (!cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_DISALLOW_TEAM_CHANGE)) {
            if (!cFESettings::Get()->IsFranchise()) {
                cFEScreen* popup = cFEManager::Get()->FindScreen("USERPROFPOPUP");
                if (popup->Get("AWAYTEAM", true)->IsVisible()) {
                    navBar->Remove(2);
                    navBar->Remove(3);
                } else {
                    if (mPanels.IsAtFirst())
                        navBar->Add(2, 15525, 0);
                    else
                        navBar->Remove(2);
                    navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
                }
            } else {
                navBar->Remove(2);
                navBar->Remove(3);
            }
        }
    }
}

// In a franchise the user is asked about a player who already has more than four points in this
// minigame; for the batting game that is against pitchers of the hand that the title over the list
// names. When the user leaves the first panel for the next one, the list is filled: the pitchers of
// the club by this year's strikeouts, or all its players by home runs. A franchise leaves out the
// injured.
void cFEMiniPlaySel::OnNavBar(int command, int pad) {
    bool wasAtFirst = mPanels.IsAtFirst();
    if (cFESettings::Get()->IsFranchise() && mPanels.GetController() == pad &&
        command == PANEL_COMMAND_FORWARD && mPanels.GetCurrent() == &mPlayers &&
        !mPanels.IsExtraOpen()) {
        int hand;
        cFEGridGroup* list = Get("AWAYPLAYERS", true)->AsGridGroup();
        if (list->Get("TOPBAR", true)->AsGroup()->Get("HR", true)->AsText()->GetTextId() == 6554)
            hand = HAND_RIGHT;
        else
            hand = HAND_LEFT;
        int player = mPlayerList[list->GetRow() - 1];
        if (GetMiniGamePoints(player, GetMiniGame(cFESettings::Get()->GetStamp()), hand) > 4)
            AskToGoOn();
        else
            cFEOneTeamScreen::OnNavBar(PANEL_COMMAND_FORWARD, pad);
    } else {
        cFEOneTeamScreen::OnNavBar(command, pad);
        if (wasAtFirst && mPanels.GetController() == pad && command == PANEL_COMMAND_FORWARD) {
            unsigned int team = mTeam.GetTeam();
            mPlayerList.Rewind();
            if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING ||
                cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
                ListPitchers(&mPlayerList, team);
                SortByPitchingSplit(mPlayerList, PITCHING_STRIKEOUTS, STATS_THIS_YEAR,
                                    ALL_STAT_SPLITS, 1);
            } else {
                ListTeamPlayers(&mPlayerList, team);
                SortByBattingSplit(mPlayerList, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS,
                                   1);
            }
            if (cFESettings::Get()->IsFranchise())
                RemoveInjuredPlayers(&mPlayerList, 0);
        }
        ShowPlayer();
    }
}

// The profiles have closed, so the bar comes back.
void cFEMiniPlaySel::OnExtraClosed(int id, int isHome, bool confirmed) {
    cFEOneTeamScreen::OnExtraClosed(id, isHome, confirmed);
    ShowPlayer();
}

// The bar shows the player that the list is on, and nobody while the user is at the first panel, has
// the profiles open or has no controller.
void cFEMiniPlaySel::ShowPlayer() {
    if (!mPanels.IsAtFirst() && !mPanels.IsExtraOpen() && mPanels.GetController() != -1) {
        cFEGridGroup* list = Get("AWAYPLAYERS", true)->AsGridGroup();
        cFEPlayerInfoBar* bar = mPlayerInfoBar;
        bar->SetPlayer2(mPlayerList[list->GetRow() - 1]);
        mPlayerInfoBar->SelectSide(1, false);
    } else {
        mPlayerInfoBar->SetPlayer2(0);
    }
}

// Sets up the game with what was chosen. Both sides get the user's club, uniform and, outside a
// franchise, difficulty, and the user's profile lends its high scores and its name. In the batting
// game Shane Reynolds pitches, dressed up as number 99 with the name Roy. In the pitching game Mike
// Piazza bats.
void cFEMiniPlaySel::OnConfirm() {
    cBackend* backend = lbl_806192E0->mGames[0];
    cGameSettings* settings = backend->mSettings;
    unsigned int team = mTeam.GetTeam();
    cFEGridGroup* list = Get("AWAYPLAYERS", true)->AsGridGroup();
    TextureSetSource uniform = settings->mUniforms[TEAM_AWAY];
    int difficulty = settings->GetDifficulty(TEAM_AWAY);
    settings->CopyFrom(lbl_8061930C->GetSavedGameOptions());
    int day = GetDayNumber(kTradeDeadline);
    if (cFESettings::Get()->IsFranchise() == 1)
        day = lbl_8061930C->GetCurrentDay();
    if (!cFESettings::Get()->IsFranchise()) {
        settings->SetDifficulty(TEAM_AWAY, difficulty);
        settings->SetDifficulty(TEAM_HOME, difficulty);
    }
    settings->mUniforms[TEAM_HOME] = uniform;
    settings->mUniforms[TEAM_AWAY] = uniform;
    backend->SetDate(kTeamLevelMajor, 0, day, TIME_DAY);
    int profile = lbl_8061930C->GetControllerProfile(mPanels.GetController());
    unsigned short name[12];
    if (profile != -1) {
        lbl_8061930C->CopyRowLabel(profile, name, 0);
        cHighScores* scores = &backend->mConditions->mHighScores;
        scores->Copy(lbl_8061930C->GetStoredRowPayload(profile));
        scores->ClearNew();
    } else {
        USTR_decodehex(name, (const unsigned char*)"");
    }
    USTR_strcpy(backend->mConditions->mScoreName, name);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
        backend->Reset();
        backend->mConditions->SetStadium(STADIUM_MIN1DAY);
        int hitter = mPlayerList[list->GetRow() - 1];
        int pitcher = HashScopedTableKey("Shane", "Reynolds");
        int homeLineup;
        int awayLineup;
        lbl_8061930C->GetGameLineupTypes(team, team, 0, &homeLineup, &awayLineup);
        backend->mGame.GetState()->SetupMatchup(team, team, pitcher, hitter);
        cInGameTeam* home = backend->mGame.GetState()->GetTeam(TEAM_HOME);
        int row = home->mLineup.mPositions[POSITION_PITCHER];
        home->mPlayers.mPlayerRatings.WriteInt(PLAYERATTRIB_JERSEYNUM, row, 99);
        home->mPlayers.mPlayerRatings.WriteText(PLAYERTEXT_LASTNAME, row, "Roy", 0);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING ||
               cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
        if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED)
            settings->mUnk18C = 0;
        else
            settings->mUnk18C = 1;
        backend->Reset();
        backend->mConditions->SetStadium(STADIUM_MIN2DAY);
        int pitcher = mPlayerList[list->GetRow() - 1];
        int hitter = HashScopedTableKey("Mike", "Piazza");
        int homeLineup;
        int awayLineup;
        lbl_8061930C->GetGameLineupTypes(team, team, 0, &homeLineup, &awayLineup);
        backend->mGame.GetState()->Unk80081088(team, team, pitcher, hitter);
    }
}

// The user has the home side to pitch and the side of the visitors to bat. Nobody has the other one.
void cFEMiniPlaySel::StoreControllers() {
    cFEControllerSelect* select = (cFEControllerSelect*)cFEManager::Get()->GetScreen("CNTRLSELECT");
    if (select) {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING ||
            cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
            settings->SetController(TEAM_HOME, select->FindController(TEAM_AWAY));
            settings->SetController(TEAM_AWAY, -1);
        } else {
            settings->SetController(TEAM_AWAY, select->FindController(TEAM_AWAY));
            settings->SetController(TEAM_HOME, -1);
        }
        OnControllersStored();
    }
}

// Stops the pictures that are still on their way.
void cFEMiniPlaySel::OnExit() {
    cFEOneTeamScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Asks whether to go on with a player who has more than four points in this minigame: text 23450.
void cFEMiniPlaySel::AskToGoOn() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnGoOnAnswer, 0, 23450, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// The second line goes on to the next panel.
void cFEMiniPlaySel::OnGoOnAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        cFEMiniPlaySel* screen = (cFEMiniPlaySel*)owner;
        screen->cFEOneTeamScreen::OnNavBar(PANEL_COMMAND_FORWARD, screen->mPanels.GetController());
    }
}

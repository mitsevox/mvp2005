#include "common/frontend/screens/fepsteamselect.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

// Fills in the ratings of all clubs.
void fn_8055AC44(DatabaseTeamRatings* ratings, int unk);

// The parts are found when the screen comes up.
cFEPSTeamSelect::cFEPSTeamSelect(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mUnk138(0), mTeam(0),
      mLeagueSpin(0), mLogos(0), mUnk148(0), mTeamNameGroup(0), mTeamSpin(0), mBatters(0),
      mRatingsGroup(0), mLineup(1), mTeamKey(0) {}

// Finds the parts of the layout and shows the club that was chosen last, or any of the majors.
void cFEPSTeamSelect::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    mNavBar->AddAccept(1);
    mTeam = Get("AWAYTEAM", true)->AsGroup();
    mLeagueSpin = GetPath("AWAYTEAM/LEAGUESG")->AsSpinGroup();
    mLogos = GetPath("AWAYTEAM/AWAYLOGOS")->AsGroup();
    mTeamSpin = mLogos->Get("SG", true)->AsSpinGroup();
    mLogo = mTeam->GetPath("AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
    mTeamNameGroup = mTeam->GetPath("TEAMNAMEGR")->AsGroup();
    mTeamName = mTeamNameGroup->Get("TEAMNAME", true)->AsTextList();
    mColorBar = mTeam->GetPath("TEAMGRADS/COLORBAR")->AsShapeList();
    mGradient = mTeam->GetPath("TEAMGRADS/GRADIENT")->AsShapeList();
    mWordmark = mLogos->GetPath("WORDMARKGR/WORDMARK")->AsShapeList();
    mBatters = GetPath("BATTINGORDER/BATTER")->AsGridGroup();
    mBatters->Init();
    mRatingsGroup = mTeam->GetPath("AWAYINFO/AWAYRATINGS")->AsGroup();
    mProfilePopup = cFEManager::Get()->GetScreen("USERPROFPOPUP");
    mProfilePopup->SetVisible(false);
    fn_8055AC44(&mRatings, 0);
    if (cFESettings::Get()->mStampFlags & 0x2)
        SelectTeam(cFESettings::GetTeamKey(rand() % 30));
    else
        SelectTeam(cFESettings::Get()->mData.mUnk54C);
    cOnDemandManager::Get()->SetFileLimit(9);
    ShowRatings();
    ShowTeam();
}

// Remembers the club.
void cFEPSTeamSelect::OnExit() {
    cFESettings::Get()->mData.mUnk54C = mTeamKey;
    cOnDemandManager::Get()->CancelLoads();
    cFEMenuScreen::OnExit();
}

// Gives the club to both games.
void cFEPSTeamSelect::OnExited() {
    cBackend* game1 = lbl_806192E0->mGames[0];
    cBackend* game2 = lbl_806192E0->mGames[1];
    unsigned int team = cFESettings::Get()->mData.mUnk54C;
    game1->mGame.GetState()->SetupLineup(team, 1);
    game2->mGame.GetState()->SetupLineup(team, 1);
}

// Back, or on with this club.
void cFEPSTeamSelect::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        MarkEntered();
        break;
    }
}

// Another league.
bool cFEPSTeamSelect::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// The button is let go.
bool cFEPSTeamSelect::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Another league.
bool cFEPSTeamSelect::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// The button is let go.
bool cFEPSTeamSelect::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}

// Moves the selection.
bool cFEPSTeamSelect::OnUp(int pad) {
    mBatters->OnUp();
    return true;
}

// The selection stops.
bool cFEPSTeamSelect::OnUpReleased(int pad) {
    mBatters->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEPSTeamSelect::OnDown(int pad) {
    mBatters->OnDown();
    return true;
}

// The selection stops.
bool cFEPSTeamSelect::OnDownReleased(int pad) {
    mBatters->OnDownReleased();
    return true;
}

// Another club.
bool cFEPSTeamSelect::OnLeft(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// The stick is let go.
bool cFEPSTeamSelect::OnLeftReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Another club.
bool cFEPSTeamSelect::OnRight(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// The stick is let go.
bool cFEPSTeamSelect::OnRightReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Has everything on the screen follow the logo, which the group has moved on.
void cFEPSTeamSelect::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        SelectTeam(mLogo->GetTeam());
    } else if (spin == mLeagueSpin) {
        SelectLeague(spin->Get("LEAGUE", true)->AsTextList()->GetIndex());
        SelectTeam(mLogo->GetTeam());
    }
    ShowTeam();
    ShowRatings();
}

// Another batter was selected.
void cFEPSTeamSelect::OnGridMove(cFEGridGroup* grid) {
    if (grid == mBatters)
        ShowBatter();
}

// Sets everything that shows the club.
void cFEPSTeamSelect::SelectTeam(unsigned int key) {
    mLogo->SelectTeam(key, false);
    mWordmark->SelectTeam(key, false);
    mTeamName->SelectTeam(key, false);
    mColorBar->SelectTeam(key, false);
    mGradient->SelectTeam(key, false);
    mLeagueSpin->SetIndex(mLogo->GetLeague());
}

// Goes to the clubs of another league, or of a level of the minors.
void cFEPSTeamSelect::SelectLeague(int league) {
    mLeagueSpin->SetIndex(league);
    mLogo->SetLeague(league, false);
    mWordmark->SetLeague(league, false);
    mTeamName->SetLeague(league, false);
    mColorBar->SetLeague(league, false);
    mGradient->SetLeague(league, false);
}

// Fills the lineup of the club: the names, and how well each batter makes contact against
// left-handed and against right-handed pitchers.
void cFEPSTeamSelect::ShowTeam() {
    cDatabaseTableManager* database = lbl_8061930C;
    mTeamKey = mLogo->GetTeam();
    int row = mBatters->GetRow();
    Get("BATTINGORDER", true)->AsGroup()->Get("LINEUPTL", true)->AsTextList()->SetIndex(mLineup);
    unsigned int count = database->GetIndexedRowSectionMappingCapacity(mTeamKey, mLineup);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = fn_8007DF5C(database, mTeamKey, mLineup, i);
        unsigned short name[40];
        FormatPlayerName(name, player, FENAME_INITIAL);
        mBatters->SetCellText(i + 1, 0, name, FEELEMENT_TEXT_BUTTON);
        char text[30];
        sprintf(text, "%d   /   %d",
                database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, 0),
                database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, 1));
        mBatters->SetCellText(i + 1, 1, text, FEELEMENT_TEXT);
    }
    mBatters->SetHighlightsRow(true);
    mBatters->SetRow(row);
    mBatters->SetHighlighted(true);
    ShowBatter();
}

// Shows the ratings of the batter that is selected.
void cFEPSTeamSelect::ShowBatter() {
    unsigned int player =
        fn_8007DF5C(lbl_8061930C, mTeamKey, mLineup, mBatters->GetRow() - mBatters->GetFirstRow());
    cFEGroup* group = Get("INFOGROUP", true)->AsGroup();
    ShowBatterRatings(group, player, GetHands(mLineup), 1);
    unsigned short name[100];
    FormatPlayerName(name, player, FENAME_INITIAL);
    group->Get("PLAYERNAME", true)->AsText()->SetText(name);
}

// Against which hand the ratings are shown.
int cFEPSTeamSelect::GetHands(int lineup) {
    return 1;
}

// Shows the ratings of the club.
void cFEPSTeamSelect::ShowRatings() {
    unsigned int team = mLogo->GetTeam();
    ShowTeamRatings(mRatingsGroup, &mRatings, team, 1);
}

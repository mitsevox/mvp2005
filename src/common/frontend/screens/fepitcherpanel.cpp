#include "common/frontend/screens/fepitcherpanel.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

// Whether the ratings on the screen are those of the visitors.
extern int lbl_8061B2B8;

// Finds the half of the screen that belongs to the side.
void cFEPitcherPanel::Init()
{
    cFEGroup* side;
    cFEPanel::Init();
    if (mIsHome) {
        side = mScreen->Get("HOMESIDE", true)->AsGroup();
        mGameTeam = lbl_806192E0->mGames[0]->mGame.mState->GetTeam(TEAM_HOME);
    } else {
        side = mScreen->Get("AWAYSIDE", true)->AsGroup();
        mGameTeam = lbl_806192E0->mGames[0]->mGame.mState->GetTeam(TEAM_AWAY);
    }
    const unsigned short* city = lbl_8061977C->GetText(GetTeamName0IdByKey(mTeam));
    side->Get("CITY", true)->AsText()->SetText(city);
    mInfo = side->Get("INFOGROUP", true)->AsGroup();
    mList = side->Get("SPGRID", true)->AsGridGroup();
    mFace = mInfo->Get("FACE", true)->AsShape();
    mFace->SetVisible(false);
}

// Nothing of its own to do.
void cFEPitcherPanel::OnExit()
{
    cFEPanel::OnExit();
}

// The list moves up.
bool cFEPitcherPanel::OnUp(int pad)
{
    mList->OnUp();
    return true;
}

// The list stops.
bool cFEPitcherPanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    return true;
}

// The list moves down.
bool cFEPitcherPanel::OnDown(int pad)
{
    mList->OnDown();
    return true;
}

// The list stops.
bool cFEPitcherPanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    return true;
}

// Starts at the pitcher the club would use anyway.
void cFEPitcherPanel::Open()
{
    FillList();
    int pitcher = mGameTeam->GetPlayerAtPosition(POSITION_PITCHER);
    for (int i = 0; i < mList->GetRowCount(); ++i) {
        if (mPitchers[i] == pitcher) {
            mList->SetRow(i);
            return;
        }
    }
}

// The selected pitcher starts, and the other club gets the batting order that it has against his
// hand.
void cFEPitcherPanel::Confirm()
{
    unsigned int pitcher = mPitchers[mList->GetRow()];
    if (mGameTeam->GetPlayerAtPosition(POSITION_PITCHER) != pitcher) {
        mGameTeam->SetPitcher(pitcher);
        cBackend* game = lbl_806192E0->mGames[0];
        unsigned int homeTeam = game->mGame.mState->GetTeam(TEAM_HOME)->GetTeamID();
        int isLefty = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, pitcher);
        int side = TEAM_HOME;
        if (homeTeam == mGameTeam->GetTeamID())
            side = TEAM_AWAY;
        int type = game->mGame.mState->GetTeam(side)->mLineup.mType;
        if (type == 0 || type == 2)
            type = isLefty ? 2 : 0;
        else
            type = !isLefty ? 1 : 3;
        game->mGame.mState->GetTeam(side)->LoadLineup(type);
    }
}

// The bar has come up.
void cFEPitcherPanel::OnPlayerInfoShown()
{
    mShowsPlayerInfo = 1;
}

// The bar goes away.
void cFEPitcherPanel::OnPlayerInfoHidden()
{
    mShowsPlayerInfo = 0;
}

// The bar and the list go on together.
unsigned int cFEPitcherPanel::SelectNextPlayer()
{
    mList->OnDown();
    return mPitchers[mList->GetRow()];
}

// The same upwards.
unsigned int cFEPitcherPanel::SelectPreviousPlayer()
{
    mList->OnUp();
    return mPitchers[mList->GetRow()];
}

// The selected pitcher.
unsigned int cFEPitcherPanel::GetPlayer()
{
    return mPitchers[mList->GetRow()];
}

// The bar's arrows go through all of them.
int cFEPitcherPanel::GetPlayerCount()
{
    return mPitcherCount;
}

// Fills the meters under the list.
void cFEPitcherPanel::ShowPitcher()
{
    int row = mList->GetRow();
    lbl_8061B2B8 = mIsHome == 0;
    ShowPitcherRatings(mInfo, mPitchers[row], 1, 0);
}

// By their jobs: the rotation, the long, middle and setup relievers and the closers.
void cFEPitcherPanel::FillList()
{
    int i;
    int count;
    mPitcherCount = 0;
    count = mGameTeam->GetStarterCount();
    for (i = 0; i < count; ++i) {
        int rosterIndex = mGameTeam->GetStarter(i);
        if (MayPlay(rosterIndex)) {
            mPitchers[mPitcherCount] = mGameTeam->GetPlayerID(rosterIndex);
            mRoles[mPitcherCount] = 3712;
            mPitcherCount++;
        }
    }
    count = mGameTeam->GetLongRelieverCount();
    for (i = 0; i < count; ++i) {
        int rosterIndex = mGameTeam->GetLongReliever(i);
        if (MayPlay(rosterIndex)) {
            mPitchers[mPitcherCount] = mGameTeam->GetPlayerID(rosterIndex);
            mRoles[mPitcherCount] = 3715;
            mPitcherCount++;
        }
    }
    count = mGameTeam->GetMiddleRelieverCount();
    for (i = 0; i < count; ++i) {
        int rosterIndex = mGameTeam->GetMiddleReliever(i);
        if (MayPlay(rosterIndex)) {
            mPitchers[mPitcherCount] = mGameTeam->GetPlayerID(rosterIndex);
            mRoles[mPitcherCount] = 3716;
            mPitcherCount++;
        }
    }
    count = mGameTeam->GetSetupManCount();
    for (i = 0; i < count; ++i) {
        int rosterIndex = mGameTeam->GetSetupMan(i);
        if (MayPlay(rosterIndex)) {
            mPitchers[mPitcherCount] = mGameTeam->GetPlayerID(rosterIndex);
            mRoles[mPitcherCount] = 3717;
            mPitcherCount++;
        }
    }
    count = mGameTeam->GetCloserCount();
    for (i = 0; i < count; ++i) {
        int rosterIndex = mGameTeam->GetCloser(i);
        if (MayPlay(rosterIndex)) {
            mPitchers[mPitcherCount] = mGameTeam->GetPlayerID(rosterIndex);
            mRoles[mPitcherCount] = 3711;
            mPitcherCount++;
        }
    }
    lbl_8061B2B8 = mIsHome == 0;
    mList->SetRowCount(mPitcherCount, false);
    mList->Init();
    ShowPlayerRows(mPitchers, mRoles, mPitcherCount, 0, mList, 0, 0, 1, 1, 0);
    mList->SetHighlightsRow(true);
    mList->SetHighlighted(true);
    ShowPitcher();
}

// A player who is hurt or was sent out of the game cannot.
bool cFEPitcherPanel::MayPlay(int rosterIndex)
{
    int status = mGameTeam->GetPlayerStatus(rosterIndex);
    if (status == ROSTER_INJURED || status == ROSTER_EJECTED)
        return false;
    return true;
}

// Another pitcher is selected.
void cFEPitcherPanel::OnGridMove(cFEGridGroup* grid)
{
    if (grid == mList)
        ShowPitcher();
}

// The pointer does nothing.
bool cFEPitcherPanel::Unk258(cFEElement* element, int row, int column, int value)
{
    return false;
}

// A closed list still shows which pitcher was picked.
void cFEPitcherPanel::SetEnabled(bool enabled)
{
    bool isSelected = false;
    int row = mList->GetRow();
    if (enabled) {
        mList->SetEnabled(true);
    } else {
        isSelected = true;
        mList->SetEnabled(false);
    }
    for (int column = 0; column < 3; ++column) {
        cFEGroup* cell = mList->GetCell(row, column);
        cell->SetEnabled(true);
        cell->SetSelected(isSelected);
    }
}

#include "common/frontend/screens/felineuppanel.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"

#include <stdio.h>

// Finds the half of the screen that belongs to the side, and the pitcher the club will bat against.
void cFELineupPanel::Init()
{
    cFEPanel::Init();
    cBackend* game = gGameStore->mGames[0];
    int side = mIsHome == 1 ? TEAM_HOME : TEAM_AWAY;
    cFEGroup* half;
    if (side == TEAM_HOME)
        half = mScreen->Get("HOMESIDE", true)->AsGroup();
    else
        half = mScreen->Get("AWAYSIDE", true)->AsGroup();
    mGameTeam = game->mGame.mState->GetTeam(side);
    mLineupType = mGameTeam->mLineup.mType;
    const unsigned short* city = gLocale->GetText(GetTeamName0IdByKey(mTeam));
    half->Get("CITY", true)->AsText()->SetText(city);
    if (!cFESettings::Get()->IsFranchise())
        half->GetPath("TITLES/ENERGY")->AsText()->SetTextId(3207);
    mInfo = half->Get("INFOGROUP", true)->AsGroup();
    mList = half->Get("LINEUP", true)->AsGridGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mFace = mInfo->Get("FACE", true)->AsShape();
    mVsLefties = mInfo->Get("VSLHP", true)->AsGroup();
    mVsRighties = mInfo->Get("VSRHP", true)->AsGroup();
    mDone = half->Get("DONE", true)->AsGroup();
    mWarning = half->Get("WARNING", true)->AsGroup();
    mWarning->SetLayer(mWarning->mLayer + 1);
    mWarning->SetVisible(false);
    mFace->SetVisible(false);
    cInGameTeam* otherTeam = game->mGame.mState->GetTeam(side ^ 1);
    unsigned char pitcher = otherTeam->mLineup.mPositions[POSITION_PITCHER];
    mOtherPitcher = otherTeam->GetPlayerID(pitcher);
    mOtherPitcherHand = otherTeam->GetThrowingHand(pitcher);
}

// Two players of the bench cannot trade places, so the buttons for it go.
void cFELineupPanel::OnEndFrame()
{
    if (mPicked >= NUM_BATTERS && mList->GetRow() >= NUM_BATTERS) {
        mNavBar->Remove(2);
        mNavBar->Remove(0);
    }
}

// From the first row the button over the list.
bool cFELineupPanel::OnUp(int pad)
{
    if (mList->GetRow() == 0 && mDone->IsVisible()) {
        FrontendAudio::Get()->Play(153);
        mDone->SetHighlighted(true);
        mList->SetHighlighted(false);
    } else if (!IsWarningShown()) {
        mList->OnUp();
    }
    return true;
}

// The list stops.
bool cFELineupPanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    return true;
}

// From the button back into the list.
bool cFELineupPanel::OnDown(int pad)
{
    if (!mIsReady) {
        if (mDone->mHighlighted) {
            FrontendAudio::Get()->Play(154);
            mDone->SetHighlighted(false);
            mList->SetHighlighted(true);
        } else if (!IsWarningShown()) {
            mList->OnDown();
        }
    }
    return true;
}

// The list stops.
bool cFELineupPanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    return true;
}

// Starts on the button when there is one.
void cFELineupPanel::Open()
{
    FillList(1);
    if (mDone->IsVisible())
        mDone->SetHighlighted(true);
    else
        mDone->SetHighlighted(false);
    mList->SetHighlighted(false);
}

// The bar has come up.
void cFELineupPanel::OnPlayerInfoShown()
{
    mShowsPlayerInfo = 1;
}

// The bar goes away.
void cFELineupPanel::OnPlayerInfoHidden()
{
    mShowsPlayerInfo = 0;
}

// The bar and the list go on together.
unsigned int cFELineupPanel::SelectNextPlayer()
{
    mList->OnDown();
    return GetPlayer();
}

// The same upwards.
unsigned int cFELineupPanel::SelectPreviousPlayer()
{
    mList->OnUp();
    return GetPlayer();
}

// The selected player.
unsigned int cFELineupPanel::GetPlayer()
{
    return GetPlayerAt(mList->GetRow());
}

// The bar's arrows go through all of them.
int cFELineupPanel::GetPlayerCount()
{
    return mPlayerCount;
}

// Fills the meters under the list, for the hand of the other club's pitcher.
void cFELineupPanel::ShowPlayer()
{
    unsigned int player = GetPlayerAt(mList->GetRow());
    int hands = 1;
    if (mOtherPitcherHand == 1)
        hands = 0;
    gLineupSide = mIsHome == 0;
    ShowBatterRatings(mInfo, player, hands, 1);
}

// The batting order, an empty row with the word "Bench", and the players of the bench who may play.
// A new list also reads them from the game.
void cFELineupPanel::FillList(int isNew)
{
    if (isNew) {
        int i;
        int batterCount = mGameTeam->mLineup.mOrder.GetCount();
        for (i = 0; i < batterCount; ++i) {
            mPlayers[mPlayerCount] = mGameTeam->GetBatter(i);
            mPositions[mPlayerCount] = mGameTeam->FindPositionByPlayer(mPlayers[mPlayerCount]);
            mPlayerCount++;
        }
        bool isOnBench = true;
        int rosterCount = mGameTeam->mRosterCount;
        for (i = 0; i < rosterCount; ++i) {
            unsigned char rosterIndex = i;
            unsigned int player = mGameTeam->GetPlayerID(rosterIndex);
            if (mGameTeam->IsPlayerPitcher(player) == 1)
                isOnBench = false;
            for (int j = 0; j < batterCount; ++j) {
                if (mPlayers[j] == player) {
                    isOnBench = false;
                    break;
                }
            }
            if (isOnBench == true && MayPlay(rosterIndex) == true) {
                mPlayers[mPlayerCount] = player;
                mPositions[mPlayerCount] = mGameTeam->GetPrimaryPosition(rosterIndex);
                mPlayerCount++;
            }
            isOnBench = true;
        }
        mList->SetSkipsDisabled(true);
        mList->SetRowCount(mPlayerCount + 1, false);
        mList->Init();
        mList->SetHighlightsRow(true);
    }
    for (int i = 0; i < mGameTeam->mLineup.mOrder.GetCount(); ++i) {
        char number[16];
        sprintf(number, "%d", i + 1);
        mList->SetCellText(i, 0, number, FEELEMENT_TEXT_BUTTON);
    }
    gLineupSide = mIsHome == 0;
    ShowPlayerRows(mPlayers, mPositions, mGameTeam->mLineup.mOrder.GetCount(), 0, mList, 0, 1, 0, 0,
                   1);
    mList->SetCellVisible(9, 0, false);
    mList->SetCellEnabled(9, 0, false);
    mList->SetCellVisible(9, 1, false);
    mList->SetCellEnabled(9, 1, false);
    mList->SetCellText(9, 2, gLocale->GetText(13051), FEELEMENT_TEXT);
    mList->SetCellEnabled(9, 2, false);
    mList->SetCellVisible(9, 3, false);
    mList->SetCellEnabled(9, 3, false);
    mList->SetCellVisible(9, 4, false);
    mList->SetCellEnabled(9, 4, false);
    ShowPlayerRows(mPlayers, mPositions, mPlayerCount, mGameTeam->mLineup.mOrder.GetCount(), mList,
                   10, 1, 0, 0, 1);
    mList->SetHighlighted(true);
    ShowPlayer();
}

// A player who is hurt or was sent out of the game cannot.
bool cFELineupPanel::MayPlay(int rosterIndex)
{
    int status = mGameTeam->GetPlayerStatus(rosterIndex);
    if (status == ROSTER_INJURED || status == ROSTER_EJECTED)
        return false;
    return true;
}

// Another player is selected.
void cFELineupPanel::OnGridMove(cFEGridGroup* grid)
{
    if (grid == mList)
        ShowPlayer();
}

// The pointer does nothing.
bool cFELineupPanel::OnRightClick(cFEElement* element, int row, int column, int value)
{
    return false;
}

// The same here.
bool cFELineupPanel::OnPointer(cFEElement* element, int row, int column, int value)
{
    return false;
}

// Closes the button and the list. An open panel is highlighted where it was left.
void cFELineupPanel::SetEnabled(bool enabled)
{
    if (enabled) {
        mDone->SetEnabled(true);
        mList->SetEnabled(true);
        FillList(0);
        if (mDone->mHighlighted && mDone->IsVisible())
            mList->SetHighlighted(false);
        else
            mList->SetHighlighted(true);
    } else {
        mDone->SetEnabled(false);
        mList->SetEnabled(false);
    }
}

// The pointer does nothing.
bool cFELineupPanel::OnClick(cFEElement* element)
{
    return false;
}

// Says what is wrong with the batting order.
void cFELineupPanel::ShowWarning(int textId)
{
    mWarning->Get("MAINTEXT", true)->AsText()->SetTextId(textId);
    mWarning->SetVisible(true);
    SetEnabled(false);
}

// The user is back in the list.
void cFELineupPanel::HideWarning()
{
    SetEnabled(true);
    mWarning->SetVisible(false);
}

// While it is up it takes the buttons.
bool cFELineupPanel::IsWarningShown()
{
    if (mWarning->IsVisible())
        return true;
    return false;
}

// Command 0 trades the spots of two players or puts one of the bench into the batting order, 1
// trades their positions in the field, and 2 closes the warning.
void cFELineupPanel::OnNavBar(int command, int pad)
{
    if (IsWarningShown()) {
        if (command == 0)
            command = 2;
        else if (command != 2)
            return;
    }
    switch (command) {
    case 0: {
        FrontendAudio::Get()->Play(163);
        if (mShowsPlayerInfo)
            break;
        int selected = mList->GetRow();
        if (selected > NUM_BATTERS)
            selected--;
        if (mPicked == -1) {
            mPicked = selected;
            mList->SetRowSelected(mList->GetRow(), true);
            break;
        }
        if (mPicked >= NUM_BATTERS && selected >= NUM_BATTERS) {
            if (mPicked != selected) {
                int row = GetRowOf(mPicked);
                mList->SetRowSelected(row, false);
                mPicked = -1;
                FillList(0);
                mPicked = selected;
                mList->SetRowSelected(mList->GetRow(), true);
                break;
            }
        } else if (mPicked != selected) {
            if (mPositions[mPicked] == POSITION_PITCHER && selected >= NUM_BATTERS
                || mPositions[selected] == POSITION_PITCHER && mPicked >= NUM_BATTERS) {
                ShowWarning(15345);
            } else {
                unsigned int other = mPlayers[selected];
                mPlayers[selected] = mPlayers[mPicked];
                mPlayers[mPicked] = other;
                if (mPicked < NUM_BATTERS && selected < NUM_BATTERS) {
                    mGameTeam->SwapLineupSpots((unsigned char)selected, (unsigned char)mPicked);
                } else if (mPicked < NUM_BATTERS || selected < NUM_BATTERS) {
                    unsigned int player = 0;
                    int position = 0;
                    if (mPicked < NUM_BATTERS) {
                        position = mPositions[mPicked];
                        player = mPlayers[mPicked];
                    } else {
                        position = mPositions[selected];
                        player = mPlayers[selected];
                    }
                    mGameTeam->AssignPosition(mGameTeam->FindRosterIndex(player, 1), position);
                }
                if (mPicked < NUM_BATTERS && selected < NUM_BATTERS
                    || mPicked >= NUM_BATTERS && selected >= NUM_BATTERS) {
                    int otherPosition = mPositions[selected];
                    mPositions[selected] = mPositions[mPicked];
                    mPositions[mPicked] = otherPosition;
                } else if (mPicked >= NUM_BATTERS) {
                    mPositions[mPicked] = gDatabase->ReadAuxiliaryIntByKey(
                        PLAYERATTRIB_PRIMARY_POSITION, mPlayers[mPicked]);
                } else {
                    mPositions[selected] = gDatabase->ReadAuxiliaryIntByKey(
                        PLAYERATTRIB_PRIMARY_POSITION, mPlayers[selected]);
                }
            }
        }
        int row = GetRowOf(mPicked);
        mList->SetRowSelected(row, false);
        mPicked = -1;
        FillList(0);
        break;
    }
    case 1: {
        FrontendAudio::Get()->Play(163);
        if (mShowsPlayerInfo)
            break;
        int selected = mList->GetRow();
        if (selected > NUM_BATTERS)
            selected--;
        if (mPicked == -1) {
            mPicked = selected;
            mList->SetRowSelected(mList->GetRow(), true);
            break;
        }
        if (mPicked != selected) {
            if (mPicked < NUM_BATTERS && selected < NUM_BATTERS) {
                if (mPositions[mPicked] == POSITION_PITCHER
                    || mPositions[selected] == POSITION_PITCHER) {
                    ShowWarning(15346);
                } else {
                    int otherPosition = mPositions[selected];
                    mPositions[selected] = mPositions[mPicked];
                    mPositions[mPicked] = otherPosition;
                    mGameTeam->PutAtPosition(mGameTeam->FindRosterIndex(mPlayers[selected], 1),
                                             mPositions[selected]);
                    mGameTeam->PutAtPosition(mGameTeam->FindRosterIndex(mPlayers[mPicked], 1),
                                             mPositions[mPicked]);
                }
            } else {
                OnNavBar(0, 0);
                break;
            }
        }
        int row = GetRowOf(mPicked);
        mList->SetRowSelected(row, false);
        mPicked = -1;
        FillList(0);
        break;
    }
    case 2:
        HideWarning();
        break;
    }
}

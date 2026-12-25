#include "common/frontend/screens/fetradeplayers.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/trademaker.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetradeconfirm.h"

#include <stdio.h>
#include <string.h>

// Starts with nothing looked up or chosen.
cFETradePlayers::cFETradePlayers(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mSide = 0;
    mSelectedSide = SIDE_USER;
    mShowsMoney = false;
}

// Has nothing of its own to find in the layout.
void cFETradePlayers::Init() {
    cFEMenuScreen::Init();
}

// Finds the parts of the screen. An offer of the computer comes with its two teams and players; any
// other trade starts with the user's team and another one, which is the team of the player that an
// email named if one did, and never the user's own. In a franchise a player whom the screen before
// picked is offered at once.
void cFETradePlayers::OnEnter() {
    cFEMenuScreen::OnEnter();
    mCanTurnUser =
        !cFESettings::Get()->IsFranchise() || !lbl_8061930C->GetSavedGameOptions()->mFairTrades;
    bool isFranchise = cFESettings::Get()->IsFranchise();
    mLeaves = 0;
    mUsesBudget =
        cFESettings::Get()->IsFranchise() && lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1;
    mShowsMoney = mUsesBudget && cFESettings::Get()->IsDynasty() &&
                  lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1;
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, OnPlayerInfoClosed, 0, true, true,
                                true, !isFranchise);
    mUser.mUnk0 = 0;
    mOpp.mUnk0 = 1;
    mUser.mPlayerCount = 0;
    mUser.mPickCount = 0;
    mOpp.mPlayerCount = 0;
    mOpp.mPickCount = 0;
    mUser.mRosterGroup = Get("USERROSTERGRP", true)->AsGroup();
    mUser.mOfferGroup = Get("USEROFFERGRP", true)->AsGroup();
    mOpp.mRosterGroup = Get("OPPROSTERGRP", true)->AsGroup();
    mOpp.mOfferGroup = Get("OPPOFFERGRP", true)->AsGroup();

    mUser.mRosterGrid = mUser.mRosterGroup->Get("GRID", true)->AsGridGroup();
    mUser.mOfferGrid = mUser.mOfferGroup->Get("GRID", true)->AsGridGroup();
    mUser.mTeamSpin = Get("USERTEAMSG", true)->AsSpinGroup();
    mUser.mTeamLogo = Get("USERTEAMLOGO", true)->AsShapeList();
    mUser.mTeamName = Get("USERTEAMNAME", true)->AsTextList();
    mUser.mLeagueSpin = Get("USERLEAGUESG", true)->AsSpinGroup();
    mUser.mLeagueList = Get("USERLEAGUE", true)->AsTextList();
    mUser.mTeamLogo->SetExtraTeams(false);
    mUser.mTeamName->SetExtraTeams(false);
    mUser.mTeamLogo->SetUnk20(1);
    mUser.mTeamName->SetUnk20(1);
    mUser.mBank = Get("BANKVAL", true)->AsText();
    mUser.mBank->SetVisible(mShowsMoney);

    mOpp.mRosterGrid = mOpp.mRosterGroup->Get("GRID", true)->AsGridGroup();
    mOpp.mOfferGrid = mOpp.mOfferGroup->Get("GRID", true)->AsGridGroup();
    mOpp.mTeamSpin = Get("OPPTEAMSG", true)->AsSpinGroup();
    mOpp.mTeamLogo = Get("OPPTEAMLOGO", true)->AsShapeList();
    mOpp.mTeamName = Get("OPPTEAMNAME", true)->AsTextList();
    mOpp.mLeagueSpin = Get("OPPLEAGUESG", true)->AsSpinGroup();
    mOpp.mLeagueList = Get("OPPLEAGUE", true)->AsTextList();
    mOpp.mTeamLogo->SetExtraTeams(false);
    mOpp.mTeamName->SetExtraTeams(false);
    mOpp.mTeamLogo->SetUnk20(1);
    mOpp.mTeamName->SetUnk20(1);
    mOpp.mBank = Get("BANKVAL1", true)->AsText();
    mOpp.mBank->SetVisible(mShowsMoney);

    AddLeagues(&mUser);
    AddLeagues(&mOpp);
    ApplyLeague(&mUser);
    ApplyLeague(&mOpp);
    SelectSide(SIDE_USER);

    mIsCpuOffer = cFESettings::Get()->GetStamp() == FE_STAMP_REVIEW_CPU_INITIATED_TRADE;
    if (mIsCpuOffer) {
        ReadTrade(cFESettings::Get()->mData.GetLinkRow(), &mOpp, &mUser);
        ListPlayers(&mUser);
        ListPlayers(&mOpp);
    } else {
        if (lbl_8061930C->CountLabelRows()) {
            mUser.SelectTeam(lbl_8061930C->GetLabelRowWord(0));
        } else {
            mUser.SelectTeam(cFESettings::GetUserTeamKey());
        }
        if (cFESettings::Get()->GetStamp() == FE_STAMP_EMAIL) {
            unsigned int team = lbl_8061930C->GetPlayerTeam(cFESettings::Get()->mData.mUnk070);
            if (team) {
                mOpp.SelectTeam(team);
                cFESettings::Get()->mData.SetUnk070(0);
            } else {
                mOpp.SelectTeam(cFESettings::GetDefaultTeamKey());
            }
        } else {
            mOpp.SelectTeam(cFESettings::GetDefaultTeamKey());
        }
        if (mOpp.GetTeam() == mUser.GetTeam()) {
            int next = (mOpp.mTeamLogo->GetIndex() + 1) % mOpp.mTeamLogo->GetCount();
            mOpp.SelectTeam(mOpp.mTeamLogo->GetTeamKeyAt(next));
        }
        ClearPicks(&mUser);
        ClearPicks(&mOpp);
    }
    mUser.mLeagueList->SelectValue(lbl_8061930C->GetTeamLevel(mUser.GetTeam()));
    mOpp.mLeagueList->SelectValue(lbl_8061930C->GetTeamLevel(mOpp.GetTeam()));

    mUser.mTotalSalary = Get("E1", true)->AsText();
    mOpp.mTotalSalary = Get("E9999", true)->AsText();
    Get("BOTTOMTEXT", true)->SetVisible(mUsesBudget);
    Get("DYNONLYTEXT", true)->SetVisible(mShowsMoney);
    GetPath("ART/RT1")->SetVisible(mUsesBudget && !mShowsMoney);
    GetPath("ART/DYNONLY")->SetVisible(mShowsMoney);
    GetPath("ART/GREYLINE")->SetVisible(mUsesBudget);
    GetPath("ART/GREYLINE1")->SetVisible(mUsesBudget);
    GetPath("ART/GRADIENT1")->SetVisible(mUsesBudget);
    if (mIsCpuOffer)
        Get("OPPTEAMSG", true)->AsSpinGroup()->SetEnabled(false);

    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    UpdateNavBar();
    if (cFESettings::Get()->IsFranchise()) {
        int player = cFESettings::Get()->mData.mUnk60C;
        if (player)
            PickPlayer(player);
        cFESettings::Get()->mData.mUnk60C = 0;
    }
    ShowBothTeams();
}

// Takes back every player that a side offers. The list is marked before that, so the marks stay
// until it is marked again.
void cFETradePlayers::ClearPicks(cTradeSide* side) {
    unsigned int picks[MAX_PICKS];
    for (int i = 0; i < MAX_PICKS; ++i)
        picks[i] = side->mPicks[i];
    MarkPicks(side);
    side->mOfferGrid->SetRowCount(0, false);
    side->mOfferGrid->Init();
    side->mPickCount = 0;
    for (int i = 0; i < MAX_PICKS; ++i)
        side->mPicks[i] = 0;
}

// Lights the list of the side in use and lets its team and its league be turned, unless the bar
// shows a player of that side. In a franchise with fair trades the user's team stays, and the
// league can be turned only for a team whose club plays this season.
void cFETradePlayers::UpdateControls() {
    mUser.mRosterGrid->SetHighlighted(false);
    mUser.mOfferGrid->SetHighlighted(false);
    mOpp.mRosterGrid->SetHighlighted(false);
    mOpp.mOfferGrid->SetHighlighted(false);
    mUser.mTeamSpin->SetEnabled(false);
    mUser.mLeagueSpin->SetEnabled(false);
    mOpp.mTeamSpin->SetEnabled(false);
    mOpp.mLeagueSpin->SetEnabled(false);
    switch (mSelectedSide) {
    case SIDE_USER:
        mSide = &mUser;
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        break;
    case SIDE_OPPONENT:
        mSide = &mOpp;
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_LEFT, false);
        break;
    }
    if (!HasInfoOfSide()) {
        mSide->mRosterGrid->SetHighlighted(true);
        if (mCanTurnUser || mSide != &mUser)
            mSide->mTeamSpin->SetEnabled(true);
        bool isActive = lbl_8061930C->IsTeamActive(mSide->GetTeam());
        mSide->mLeagueSpin->SetEnabled(isActive);
    }
}

// Makes one of the two sides the one in use.
void cFETradePlayers::SelectSide(int side) {
    mSelectedSide = side;
    UpdateControls();
}

// Keeps the selection in the column of the names. The details follow it to the new player when
// they show one of the same side.
void cFETradePlayers::Unk240() {
    if (mSide->mRosterGrid->GetColumn() != 1)
        mSide->mRosterGrid->SetColumn(1);
    if (mSide == &mOpp) {
        if (mPlayerInfoBar->GetPlayer1() && GetSelectedPlayer() != mPlayerInfoBar->GetPlayer1())
            mPlayerInfoBar->SetPlayer1(GetSelectedPlayer());
    } else if (mSide == &mUser) {
        if (mPlayerInfoBar->GetPlayer2() && GetSelectedPlayer() != mPlayerInfoBar->GetPlayer2())
            mPlayerInfoBar->SetPlayer2(GetSelectedPlayer());
    }
    UpdateNavBar();
}

// Shows both sides of the trade again.
void cFETradePlayers::ShowBothTeams() {
    ShowSide(&mUser);
    ShowSide(&mOpp);
    UpdateControls();
}

// Takes the players of a side's team that are not injured, the best first.
void cFETradePlayers::ListPlayers(cTradeSide* side) {
    cPlayerList<40> players;
    ListTeamPlayers(&players, side->GetTeam());
    RemoveInjuredPlayers(&players, 0);
    SortByOverall(&players, 1);
    side->mPlayerCount = players.GetCount();
    players.First();
    for (int i = 0; i < side->mPlayerCount; ++i) {
        side->mPlayers[i] = players.Get();
        players.Step();
    }
}

// Fills the list of a side's team with the position, the name and the overall rating. A player
// without a contract cannot be picked.
void cFETradePlayers::ShowPlayers(cTradeSide* side) {
    cFEGridGroup* grid = side->mRosterGrid;
    int count = side->mPlayerCount;
    cDatabaseTableManager* tables = lbl_8061930C;
    char text[500];
    unsigned short name[30];

    grid->SetRowCount(count, false);
    grid->Init();
    for (int i = 0; i < count; ++i) {
        unsigned int player = side->mPlayers[i];
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        grid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", overall);
        grid->SetCellText(i, 2, text, FEELEMENT_TEXT);
        if (tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) <= 0)
            grid->SetRowEnabled(i, false);
        else
            grid->SetRowEnabled(i, true);
    }
    grid->SetSkipsDisabled(false);
    MarkPicks(side);
    grid->SetHighlighted(true);
}

// Fills the list of what a side offers, with what these players earn together and, in a dynasty
// with a budget, the money that the club has left.
void cFETradePlayers::ShowPicks(cTradeSide* side) {
    cFEGridGroup* grid = side->mOfferGrid;
    int count = side->mPickCount;
    cDatabaseTableManager* tables = lbl_8061930C;
    char text[500];
    unsigned short name[30];

    grid->SetRowCount(count, false);
    side->mOfferGrid->Init();
    for (int i = 0; i < count; ++i) {
        unsigned int player = side->mPicks[i];
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        grid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(name, player, FENAME_INITIAL);
        grid->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", overall);
        grid->SetCellText(i, 2, text, FEELEMENT_TEXT);
    }
    grid->SetHighlighted(true);

    float salary = 0.0f;
    for (int i = 0; i < side->mPickCount; ++i)
        salary += lbl_8061930C->ReadAuxiliaryFloatByKey(PLAYER_SALARY, side->mPicks[i]);
    FormatMillions(name, salary);
    side->mTotalSalary->SetText(name);
    if (mShowsMoney) {
        FormatMillions(name, lbl_8061930C->GetMoneyLeft(tables->GetOrganization(side->GetTeam())));
        side->mBank->SetText(name);
    }
}

// Lists the majors and the three minor leagues for a side.
void cFETradePlayers::AddLeagues(cTradeSide* side) {
    cFETextList* list = side->mLeagueList;
    list->Clear();
    list->Add(16311, kTeamLevelMajor);
    list->Add(16312, kTeamLevelAAA);
    list->Add(16313, kTeamLevelAA);
    list->Add(23066, kTeamLevelA);
}

// Offers the teams of the league that a side has turned to. In a franchise with fair trades the
// user stays with the own club, so its team in that league is the only one.
void cFETradePlayers::ApplyLeague(cTradeSide* side) {
    int league = side->mLeagueList->GetValue();
    side->mTeamLogo->SetLeague(league, false);
    side->mTeamName->SetLeague(league, false);
    if (!mCanTurnUser && side == &mUser) {
        cDatabaseTableManager* tables = lbl_8061930C;
        unsigned int organization = tables->GetLabelRowWord(0);
        unsigned int team;
        switch (league) {
        case kTeamLevelMajor:
            team = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
            break;
        case kTeamLevelAAA:
            team = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
            break;
        case kTeamLevelAA:
            team = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
            break;
        case kTeamLevelA:
            team = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
            break;
        default:
            team = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
            break;
        }
        side->SelectTeam(team);
        side->mTeamSpin->SetEnabled(false);
    }
}

// Shows the team of a side and what it offers.
void cFETradePlayers::ShowSide(cTradeSide* side) {
    ListPlayers(side);
    ShowPlayers(side);
    ShowPicks(side);
}

// Whether a side offers this player.
bool cFETradePlayers::IsPicked(cTradeSide* side, unsigned int player) {
    for (int i = 0; i < side->mPickCount; ++i) {
        if (player == side->mPicks[i])
            return true;
    }
    return false;
}

// Takes a player out of a side's offer, or puts the player in when there is room.
void cFETradePlayers::TogglePick(cTradeSide* side, unsigned int player) {
    int index = -1;
    for (int i = 0; i < side->mPickCount; ++i) {
        if (player == side->mPicks[i]) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        if (side->mPickCount < MAX_PICKS) {
            side->mPicks[side->mPickCount] = player;
            ++side->mPickCount;
        }
    } else {
        for (int i = index + 1; i < side->mPickCount; ++i)
            side->mPicks[i - 1] = side->mPicks[i];
        --side->mPickCount;
    }
    ShowPicks(side);
    MarkPicks(side);
}

// Starts the trade with one player, who is offered by the user when one of the club's four teams
// has the player, else by the other side.
void cFETradePlayers::PickPlayer(unsigned int player) {
    cDatabaseTableManager* tables = lbl_8061930C;
    cTradeSide* side = &mOpp;
    unsigned int organization = tables->GetLabelRowWord(0);
    unsigned int majors = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    unsigned int tripleA = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    unsigned int doubleA = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    unsigned int singleA = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    unsigned int team = tables->GetPlayerTeam(player);
    if (team == majors || team == tripleA || team == doubleA || team == singleA)
        side = &mUser;
    side->SelectTeam(team);
    side->mLeagueList->SelectValue(side->mTeamLogo->GetLeague());
    ClearPicks(side);
    TogglePick(side, player);
}

// Another league or team was turned to. A team of the other side's club is passed over, and with
// another team the picks of that side are gone.
void cFETradePlayers::OnSpin(cFESpinGroup* spin, bool next) {
    for (int i = 0; i < 2; ++i) {
        cTradeSide* side = i == 0 ? &mUser : &mOpp;
        cTradeSide* other = i == 0 ? &mOpp : &mUser;
        if (spin == side->mLeagueSpin)
            ApplyLeague(side);
        if (spin == side->mTeamSpin || spin == side->mLeagueSpin) {
            if (lbl_8061930C->GetOrganization(side->GetTeam()) ==
                lbl_8061930C->GetOrganization(other->GetTeam())) {
                if (!next)
                    side->mTeamSpin->SpinPrevious();
                else
                    side->mTeamSpin->SpinNext();
            }
            // This asks about the side in use, not about the one of this turn of the loop.
            bool isActive = lbl_8061930C->IsTeamActive(mSide->GetTeam());
            side->mLeagueSpin->SetEnabled(isActive);
            if (spin == side->mLeagueSpin) {
                ShowSide(side);
                UpdateControls();
            }
        }
        if (spin == side->mTeamSpin) {
            ClearPicks(side);
            ShowSide(side);
            UpdateControls();
        }
    }
}

// Asks first whether to leave the offer of another club, else leaves.
bool cFETradePlayers::OnBack(int pad) {
    if (mIsCpuOffer) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, OnLeaveAnswer, MayNotLeave, 14572, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        popup->SetOpenSound(1);
        popup->Open();
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// The player in the selected row of the side in use, or 0.
unsigned int cFETradePlayers::GetSelectedPlayer() {
    int row = mSide->mRosterGrid->GetRow();
    return row < mSide->mPlayerCount ? mSide->mPlayers[row] : 0;
}

// Puts the selected player into the offer, or says why that is not possible.
bool cFETradePlayers::OnAccept(int pad) {
    if (HasInfoOfSide())
        return false;
    unsigned int player = GetSelectedPlayer();
    if (player) {
        if (mSide->mRosterGrid->IsCellEnabled(mSide->mRosterGrid->GetRow(),
                                              mSide->mRosterGrid->GetColumn())) {
            FrontendAudio::Get()->Play(163);
            TogglePick(mSide, player);
        } else {
            SayRowDisabled();
        }
    }
    return true;
}

// A pick in a list makes its side the one in use. On a player who is offered it also turns to the
// league of the player's team and selects the player there.
bool cFETradePlayers::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mOpp.mRosterGrid) {
        SelectSide(SIDE_OPPONENT);
    } else if (element == mUser.mRosterGrid) {
        SelectSide(SIDE_USER);
    } else {
        cTradeSide* side = 0;
        if (element == mUser.mOfferGrid) {
            SelectSide(SIDE_USER);
            side = &mUser;
        } else if (element == mOpp.mOfferGrid) {
            SelectSide(SIDE_OPPONENT);
            side = &mOpp;
        }
        if (side) {
            int league = lbl_8061930C->GetTeamLevel(lbl_8061930C->GetPlayerTeam(side->mPicks[row]));
            if (league != side->mLeagueList->GetValue()) {
                side->mLeagueList->SelectValue(league);
                ApplyLeague(side);
                ShowSide(side);
            }
            int rosterRow = FindRow(side, row);
            side->mRosterGrid->SetRow(rosterRow);
        }
    }
    return false;
}

// The same with the button for the details: selects the player and opens or closes the details.
bool cFETradePlayers::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == mOpp.mRosterGrid) {
        SelectSide(SIDE_OPPONENT);
        ((cFEGridGroup*)element)->SetRow(row);
        OnButton3(GetId());
        return false;
    }
    if (element == mUser.mRosterGrid) {
        SelectSide(SIDE_USER);
        ((cFEGridGroup*)element)->SetRow(row);
        OnButton3(GetId());
        return false;
    }
    if (element == mOpp.mOfferGrid) {
        SelectSide(SIDE_OPPONENT);
        int league = lbl_8061930C->GetTeamLevel(lbl_8061930C->GetPlayerTeam(mOpp.mPicks[row]));
        if (league != mOpp.mLeagueList->GetValue()) {
            mOpp.mLeagueList->SelectValue(league);
            ApplyLeague(&mOpp);
            ShowSide(&mOpp);
        }
        int rosterRow = FindRow(&mOpp, row);
        mOpp.mRosterGrid->SetRow(rosterRow);
        OnButton3(GetId());
        return false;
    }
    if (element == mUser.mOfferGrid) {
        SelectSide(SIDE_USER);
        int league = lbl_8061930C->GetTeamLevel(lbl_8061930C->GetPlayerTeam(mUser.mPicks[row]));
        if (league != mUser.mLeagueList->GetValue()) {
            mUser.mLeagueList->SelectValue(league);
            ApplyLeague(&mUser);
            ShowSide(&mUser);
        }
        int rosterRow = FindRow(&mUser, row);
        mUser.mRosterGrid->SetRow(rosterRow);
        OnButton3(GetId());
        return false;
    }
    return false;
}

// Nothing has to be done once the bar with the player's details is closed.
void cFETradePlayers::OnPlayerInfoClosed() {}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnLeftReleased(int pad) {
    return true;
}

// Shows the whole trade and asks whether to make it, or says why the rules do not allow it. The
// message comes only when both sides offer someone. Takes no part while the details are open.
bool cFETradePlayers::OnButton2(int pad) {
    if (HasPlayerInfo())
        return false;
    cFETradeConfirm* confirm = (cFETradeConfirm*)cFEManager::Get()->FindScreen("TRADECONFIRM");
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    DatabaseLinkRow trade;
    WriteTrade(&mUser, &mOpp, &trade);
    const unsigned short* message;
    if (!CheckTrade(&trade, mUsesBudget, &message)) {
        if (mUser.mPickCount > 0 && mOpp.mPickCount > 0) {
            popup->Set(this, OnRefusalClosed, MayNotLeave, message, 1, -1, 1,
                       lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
            popup->SetOpenSound(1);
            popup->Open();
        }
    } else {
        confirm->Set(this, cFETradeConfirm::TRADE_BY_USER, OnTradeAnswer,
                     lbl_8061930C->GetOrganization(mOpp.GetTeam()),
                     lbl_8061930C->GetOrganization(mUser.GetTeam()),
                     Max(mUser.mPickCount, mOpp.mPickCount));
        for (int i = 0; i < mOpp.mPickCount; ++i) {
            unsigned int player = mOpp.mPicks[i];
            confirm->ShowPlayer(player, cFETradeConfirm::LEFT, i,
                                lbl_8061930C->GetPlayerTeam(player));
        }
        for (int i = 0; i < mUser.mPickCount; ++i) {
            unsigned int player = mUser.mPicks[i];
            confirm->ShowPlayer(player, cFETradeConfirm::RIGHT, i,
                                lbl_8061930C->GetPlayerTeam(player));
        }
        confirm->SetOpenSound(1);
        confirm->Open();
    }
    return true;
}

// Opens the details of the selected player on the player's side of the bar, or closes them. The
// team and the league cannot be turned meanwhile. After that the user's team stays off in every
// franchise, also in one without fair trades, until a side is picked again.
bool cFETradePlayers::OnButton3(int pad) {
    if (!mSide)
        return true;
    if (GetSelectedPlayer()) {
        if (mSide == &mUser) {
            if (!mPlayerInfoBar->GetPlayer2()) {
                mPlayerInfoBar->SetPlayer2(GetSelectedPlayer());
                mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
                mSide->mTeamSpin->SetEnabled(false);
                mSide->mLeagueSpin->SetEnabled(false);
            } else {
                mPlayerInfoBar->SetPlayer2(0);
                if (!cFESettings::Get()->IsFranchise())
                    mSide->mTeamSpin->SetEnabled(true);
                mSide->mLeagueSpin->SetEnabled(true);
                mUser.mRosterGrid->SetHighlighted(true);
            }
        } else if (mSide == &mOpp) {
            if (!mPlayerInfoBar->GetPlayer1()) {
                mPlayerInfoBar->SetPlayer1(GetSelectedPlayer());
                mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_LEFT, false);
                mSide->mTeamSpin->SetEnabled(false);
                mSide->mLeagueSpin->SetEnabled(false);
            } else {
                mPlayerInfoBar->SetPlayer1(0);
                mSide->mTeamSpin->SetEnabled(true);
                mSide->mLeagueSpin->SetEnabled(true);
                mOpp.mRosterGrid->SetHighlighted(true);
            }
        }
        FrontendAudio::Get()->Play(163);
    }
    return true;
}

// Goes over to the other team's side. Unlike OnRight it stops only the turning back, so a team that
// is being turned on goes on turning.
bool cFETradePlayers::OnLeft(int pad) {
    if (mSelectedSide > SIDE_OPPONENT)
        FrontendAudio::Get()->Play(155);
    --mSelectedSide;
    if (mSelectedSide < SIDE_OPPONENT)
        mSelectedSide = SIDE_OPPONENT;
    SelectSide(mSelectedSide);
    OnPreviousReleased(pad);
    return true;
}

// Goes over to the user's side.
bool cFETradePlayers::OnRight(int pad) {
    if (mSelectedSide < SIDE_USER)
        FrontendAudio::Get()->Play(156);
    ++mSelectedSide;
    if (mSelectedSide > SIDE_USER)
        mSelectedSide = SIDE_USER;
    SelectSide(mSelectedSide);
    OnPreviousReleased(pad);
    OnNextReleased(pad);
    return true;
}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnRightReleased(int pad) {
    return true;
}

// Moves up in the list of the side in use.
bool cFETradePlayers::OnUp(int pad) {
    mSide->mRosterGrid->OnUp();
    return true;
}

// Up was let go: the list stops scrolling.
bool cFETradePlayers::OnUpReleased(int pad) {
    mSide->mRosterGrid->OnUpReleased();
    return true;
}

// Moves down in the list of the side in use.
bool cFETradePlayers::OnDown(int pad) {
    mSide->mRosterGrid->OnDown();
    return true;
}

// Down was let go: the list stops scrolling.
bool cFETradePlayers::OnDownReleased(int pad) {
    mSide->mRosterGrid->OnDownReleased();
    return true;
}

// Turns back the team whose list is in use.
bool cFETradePlayers::OnPrevious(int pad) {
    if (mSelectedSide == SIDE_OPPONENT) {
        Get("OPPTEAMSG", true)->AsSpinGroup()->OnPrevious(true);
    } else if (mSelectedSide == SIDE_USER) {
        Get("USERTEAMSG", true)->AsSpinGroup()->OnPrevious(true);
    }
    return false;
}

// Stops turning both teams back.
bool cFETradePlayers::OnPreviousReleased(int pad) {
    Get("OPPTEAMSG", true)->AsSpinGroup()->OnPreviousReleased();
    Get("USERTEAMSG", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Turns on the team whose list is in use.
bool cFETradePlayers::OnNext(int pad) {
    if (mSelectedSide == SIDE_OPPONENT) {
        Get("OPPTEAMSG", true)->AsSpinGroup()->OnNext(true);
    } else if (mSelectedSide == SIDE_USER) {
        Get("USERTEAMSG", true)->AsSpinGroup()->OnNext(true);
    }
    return false;
}

// Stops turning both teams on.
bool cFETradePlayers::OnNextReleased(int pad) {
    Get("OPPTEAMSG", true)->AsSpinGroup()->OnNextReleased();
    Get("USERTEAMSG", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Turns back the league of the team whose list is in use.
bool cFETradePlayers::OnPrevious2(int pad) {
    if (mSelectedSide == SIDE_OPPONENT) {
        mOpp.mLeagueSpin->OnPrevious(true);
    } else if (mSelectedSide == SIDE_USER) {
        mUser.mLeagueSpin->OnPrevious(true);
    }
    return false;
}

// Stops turning both leagues back.
bool cFETradePlayers::OnPrevious2Released(int pad) {
    mOpp.mLeagueSpin->OnPreviousReleased();
    mUser.mLeagueSpin->OnPreviousReleased();
    return false;
}

// Turns on the league of the team whose list is in use.
bool cFETradePlayers::OnNext2(int pad) {
    if (mSelectedSide == SIDE_OPPONENT) {
        mOpp.mLeagueSpin->OnNext(true);
    } else if (mSelectedSide == SIDE_USER) {
        mUser.mLeagueSpin->OnNext(true);
    }
    return false;
}

// Stops turning both leagues on.
bool cFETradePlayers::OnNext2Released(int pad) {
    mOpp.mLeagueSpin->OnNextReleased();
    mUser.mLeagueSpin->OnNextReleased();
    return false;
}

// Whether a side offers just the players that one side of a trade gives, in any order.
bool cFETradePlayers::HasSamePicks(const DatabaseLinkRow* trade, int section, cTradeSide* side) {
    if (side->mPickCount != CountDatabaseLinkSectionWords(trade, section))
        return false;
    for (int i = 0; i < side->mPickCount; ++i) {
        bool isFound = false;
        for (unsigned int j = 0; j < CountDatabaseLinkSectionWords(trade, section); ++j) {
            if (side->mPicks[i] == GetDatabaseLinkSectionWord(trade, section, j)) {
                isFound = true;
                break;
            }
        }
        if (!isFound)
            return false;
    }
    return true;
}

// Makes the trade when the other club takes it, and says what it was or that it is refused. The
// computer's own offer is taken for sure as long as nobody was changed.
void cFETradePlayers::MakeOffer() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    DatabaseLinkRow* offer = cFESettings::Get()->mData.GetLinkRow();
    bool isCpuOffer =
        mIsCpuOffer && HasSamePicks(offer, 0, &mOpp) && HasSamePicks(offer, 1, &mUser);
    DatabaseLinkRow trade;
    WriteTrade(&mUser, &mOpp, &trade);
    SortTrade(&trade);
    if (isCpuOffer || IsTradeAccepted(&trade)) {
        unsigned short text[1000];
        MakeTrade(&trade);
        popup->Save();
        FormatTrade(text, &trade);
        popup->Set(this, OnTradeDone, MayNotLeave, text, 1, -1, 1, lbl_8061977C->GetText(9950),
                   0, 0, 0, 0, false);
    } else {
        popup->Save();
        popup->Set(this, OnRefusalClosed, MayNotLeave, 9101, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    }
    popup->SetOpenSound(0);
    popup->Open();
    popup->ClearSaved();
}

// Nothing has to be done once the message is closed.
void cFETradePlayers::OnRefusalClosed(int choice, cFEMenuScreen* owner) {}

// The answer to the question whether to make the trade.
void cFETradePlayers::OnTradeAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1)
        ((cFETradePlayers*)owner)->MakeOffer();
}

// The trade is made: both sides start over with their new players.
void cFETradePlayers::OnTradeDone(int choice, cFEMenuScreen* owner) {
    cFETradePlayers* screen = (cFETradePlayers*)owner;
    cTradeSide* sides[2] = {&screen->mUser, &screen->mOpp};
    for (int i = 0; i < 2; ++i)
        sides[i]->mPickCount = 0;
    screen->ShowBothTeams();
}

// Marks the players in a side's list who are offered.
void cFETradePlayers::MarkPicks(cTradeSide* side) {
    for (int i = 0; i < side->mPlayerCount; ++i)
        side->mRosterGrid->SetCellSelected(i, 1, IsPicked(side, side->mPlayers[i]));
    side->mRosterGrid->SetHighlighted(true);
}

// The answer to the question whether to leave the offer of another club. Yes goes back.
void cFETradePlayers::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        ((cFETradePlayers*)owner)->mLeaves = 1;
        owner->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(owner);
    }
}

// Whether the bar with the players' details shows one of the other team.
bool cFETradePlayers::HasInfoOfOpponent() {
    return mPlayerInfoBar->GetPlayer1() != 0;
}

// Whether it shows one of the user's team.
bool cFETradePlayers::HasInfoOfUser() {
    return mPlayerInfoBar->GetPlayer2() != 0;
}

// Whether it shows a player of the side in use.
bool cFETradePlayers::HasInfoOfSide() {
    if (mSide == &mOpp)
        return HasInfoOfOpponent();
    if (mSide == &mUser)
        return HasInfoOfUser();
    return false;
}

// Whether it shows any player.
bool cFETradePlayers::HasPlayerInfo() {
    return HasInfoOfOpponent() || HasInfoOfUser();
}

// Offers the buttons that fit: the details or their end, the trade once both sides have a pick, and
// for the selected player to be picked or dropped, with room for three on each side.
void cFETradePlayers::UpdateNavBar() {
    mNavBar->AddBack();
    mNavBar->Add(3, HasInfoOfSide() ? 14242 : 6703);
    if (!HasPlayerInfo() && mUser.mPickCount > 0 && mOpp.mPickCount > 0)
        mNavBar->Add(2, 6717);
    else
        mNavBar->Remove(2);
    if (HasInfoOfSide()) {
        mNavBar->Remove(0);
    } else if (mSide->mRosterGrid->GetRow() < mSide->mPlayerCount) {
        unsigned int player = mSide->mPlayers[mSide->mRosterGrid->GetRow()];
        bool isPicked = false;
        for (int i = 0; i < mSide->mPickCount; ++i) {
            if (player == mSide->mPicks[i]) {
                isPicked = true;
                break;
            }
        }
        if (isPicked)
            mNavBar->Add(0, 6726);
        else if (mSide->mPickCount < MAX_PICKS)
            mNavBar->Add(0, 6725);
        else
            mNavBar->Remove(0);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
}

// Goes back once the user has said yes to the question of the back button; else the layout decides.
void cFETradePlayers::GetNextScreen(char* name) {
    name[0] = 0;
    if (mLeaves)
        strcpy(name, "BACK");
}

// The list of the side in use is lit only while the screen has the controller.
void cFETradePlayers::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mSide->mRosterGrid->SetHighlighted(enabled);
}

// The row of an offered player in the list of the side's team, or the first row.
int cFETradePlayers::FindRow(cTradeSide* side, int pick) {
    for (int i = 0; i < side->mPlayerCount; ++i) {
        if (side->mPicks[pick] == side->mPlayers[i])
            return i;
    }
    return 0;
}

// Writes the trade down with today's date: what the first side gives, then the second.
void cFETradePlayers::WriteTrade(cTradeSide* first, cTradeSide* second, DatabaseLinkRow* trade) {
    ClearDatabaseLinkRow(trade);
    WriteDatabaseLinkRowKeysAndTag(trade, first->GetTeam(), second->GetTeam(),
                                   cSeason::Get()->GetCurrentDay());
    for (int i = 0; i < 2; ++i) {
        cTradeSide* side = i == 0 ? first : second;
        for (int j = 0; j < side->mPickCount; ++j)
            AppendDatabaseLinkSectionWord(trade, i, side->mPicks[j]);
    }
}

// Shows a trade on two sides: the teams and the players whom they give.
void cFETradePlayers::ReadTrade(const DatabaseLinkRow* trade, cTradeSide* first,
                                cTradeSide* second) {
    for (int i = 0; i < 2; ++i) {
        cTradeSide* side = i == 0 ? first : second;
        side->SelectTeam(GetDatabaseLinkSectionKey(trade, i));
        side->mPickCount = CountDatabaseLinkSectionWords(trade, i);
        for (unsigned int j = 0; j < CountDatabaseLinkSectionWords(trade, i); ++j)
            side->mPicks[j] = GetDatabaseLinkSectionWord(trade, i, j);
    }
}

// Says that the selected player cannot be traded, with a text for each side.
void cFETradePlayers::SayRowDisabled() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, mSide == &mUser ? 19871 : 19872, 1, -1, 1, 9950, 0, 0, 0,
               0, 0);
    popup->Open();
}

// Puts the players of each side of a trade in order, the best first.
void cFETradePlayers::SortTrade(DatabaseLinkRow* trade) {
    for (int i = 0; i < 2; ++i) {
        unsigned int players[MAX_PICKS];
        int count = CountDatabaseLinkSectionWords(trade, i);
        int j = 0;
        while (CountDatabaseLinkSectionWords(trade, i)) {
            players[j++] = GetDatabaseLinkSectionWord(trade, i, 0);
            RemoveDatabaseLinkSectionWord(trade, i, 0);
        }
        for (j = 0; j < count; ++j) {
            for (int k = j + 1; k < count; ++k) {
                if (GetPlayerOverall(players[k], 0) > GetPlayerOverall(players[j], 0)) {
                    unsigned int player = players[j];
                    players[j] = players[k];
                    players[k] = player;
                }
            }
        }
        for (j = 0; j < count; ++j)
            AppendDatabaseLinkSectionWord(trade, i, players[j]);
    }
}

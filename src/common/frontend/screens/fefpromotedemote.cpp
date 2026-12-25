#include "common/frontend/screens/fefpromotedemote.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEFPromoteDemote::cFEFPromoteDemote(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mLeftGrid = 0;
    mRightGrid = 0;
    mLeftInfo = 0;
    mRightInfo = 0;
    mPromotionSpin = 0;
    mActiveGrid = 0;
    mLeftPick = -1;
    mRightPick = -1;
    mLeftShown = 0;
    mRightShown = 0;
    mOrganization = 0;
    mLeftTeam = 0;
    mRightTeam = 0;
    mIsFranchise = true;
}

// Makes room for nine pictures of players.
void cFEFPromoteDemote::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Finds the parts of the screen, chooses the organization, and picks the player the screen was
// opened for: by the depth chart, or by an email that advises to move somebody up or down between
// two levels of the organization.
void cFEFPromoteDemote::OnEnter() {
    cFEMenuScreen::OnEnter();
    bool isFromEmail = cFESettings::Get()->mStamp == FE_STAMP_EMAIL;
    mIsFranchise = cFESettings::Get()->IsFranchise();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true,
                                !mIsFranchise);
    cFEGroup* teams = Get("TEAMS", true)->AsGroup();
    cFEGroup* art = Get("ART2", true)->AsGroup();
    mLeftLogos = teams->Get("LEFTLOGO", true)->AsShapeList();
    mLeftLogos2 = art->Get("TEAMLOGO1", true)->AsShapeList();
    mLeftNames = teams->Get("LEFTNAME", true)->AsTextList();
    mRightLogos = teams->Get("RIGHTLOGO", true)->AsShapeList();
    mRightLogos2 = art->Get("TEAMLOGO", true)->AsShapeList();
    mRightNames = teams->Get("RIGHTNAME", true)->AsTextList();
    mLeftGrid = GetPath("LEFTPLAYERS/GRID")->AsGridGroup();
    mLeftInfo = Get("LEFTINFO", false)->AsGroup();
    mRightGrid = GetPath("RIGHTPLAYERS/GRID")->AsGridGroup();
    mRightInfo = Get("RIGHTINFO", false)->AsGroup();
    mOrganizationSpin = Get("ORGSG", true)->AsSpinGroup();
    mTeamNames = mOrganizationSpin->Get("TEAMNAME", true)->AsTextList();
    mTeamLogos = mOrganizationSpin->Get("TEAMLOGO", true)->AsShapeList();
    mTeamNames->SetExtraTeams(false);
    mTeamLogos->SetExtraTeams(false);
    mTeamNames->SetLeague(0, false);
    mTeamLogos->SetLeague(0, false);
    if (cFESettings::Get()->IsFranchise()) {
        mOrganization = lbl_8061930C->GetLabelRowWord(0);
        mOrganizationSpin->SetVisible(false);
        mOrganizationSpin->SetEnabled(false);
    } else {
        mOrganization = lbl_8061930C->GetOrganization(cFESettings::GetUserTeamKey());
        unsigned int team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, mOrganization);
        mTeamNames->SelectTeamByKey(team);
        mTeamLogos->SelectTeamByKey(team);
        mOrganizationSpin->SetVisible(true);
        mOrganizationSpin->SetEnabled(true);
    }
    if (isFromEmail)
        mLevels = cFESettings::Get()->mData.mUnk078;
    else
        mLevels = AAA_AND_MAJORS;
    mPromotionSpin = Get("PROMOTIONSG", true)->AsSpinGroup();
    mPromotionSpin->SetIndex(mLevels);
    mLeftPick = -1;
    mRightPick = -1;
    mActiveGrid = mLeftGrid;
    UpdateNavBar();
    ShowTeams();
    UpdateLists();
    if (cFESettings::Get()->mData.mUnk590 || isFromEmail) {
        unsigned int player;
        if (isFromEmail) {
            player = cFESettings::Get()->mData.mUnk070;
            cFESettings::Get()->mData.mUnk070 = 0;
        } else {
            player = cFESettings::Get()->mData.mUnk594;
        }
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mLeftPlayers[i] == player) {
                mLeftGrid->SetRow(i);
                mLeftGrid->SetHighlighted(true);
                mRightGrid->SetHighlighted(false);
                PickFromLeft(i);
                player = 0;
            }
        }
        for (int i = 0; i < MAX_ROSTER_PLAYERS && player; ++i) {
            if (mRightPlayers[i] == player) {
                mRightGrid->SetRow(i);
                mRightGrid->SetHighlighted(true);
                mLeftGrid->SetHighlighted(false);
                PickFromRight(i);
                player = 0;
            }
        }
    }
    ShowSelectedPlayer();
}

// Stops loading pictures.
void cFEFPromoteDemote::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Keeps both lists on the column of the names and the player information bar on the selected
// players.
void cFEFPromoteDemote::Update() {
    cFEMenuScreen::Update();
    if (mLeftGrid->GetColumn() != 1) {
        mLeftGrid->SetColumn(1);
        if (mActiveGrid != mLeftGrid)
            mLeftGrid->SetHighlighted(false);
    }
    if (mRightGrid->GetColumn() != 1) {
        mRightGrid->SetColumn(1);
        if (mActiveGrid != mRightGrid)
            mRightGrid->SetHighlighted(false);
    }
    if (mPlayerInfoBar->GetPlayer2() &&
        mPlayerInfoBar->GetPlayer2() != mRightPlayers[mRightGrid->GetRow()])
        mPlayerInfoBar->SetPlayer2(mRightPlayers[mRightGrid->GetRow()]);
    if (mPlayerInfoBar->GetPlayer1() &&
        mPlayerInfoBar->GetPlayer1() != mLeftPlayers[mLeftGrid->GetRow()])
        mPlayerInfoBar->SetPlayer1(mLeftPlayers[mLeftGrid->GetRow()]);
    UpdateNavBar();
}

// Picks the selected player to change places with one of the other club.
bool cFEFPromoteDemote::OnAccept(int pad) {
    if (IsPlayerInfoShown())
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mLeftGrid) {
        PickFromLeft(row);
    } else if (mActiveGrid == mRightGrid) {
        PickFromRight(row);
    }
    ShowSelectedPlayer();
    return true;
}

// Goes back to the depth chart when that opened the screen.
bool cFEFPromoteDemote::OnBack(int pad) {
    cFEScreenName name;
    if (cFESettings::Get()->mData.mUnk590)
        name = "DEPTHCHART";
    else
        name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Opens or closes the player information bar for the selected player.
bool cFEFPromoteDemote::OnButton3(int pad) {
    if (IsActivePlayerShown()) {
        FrontendAudio::Get()->Play(163);
        if (mActiveGrid == mLeftGrid)
            mPlayerInfoBar->SetPlayer1(0);
        else if (mActiveGrid == mRightGrid)
            mPlayerInfoBar->SetPlayer2(0);
    } else {
        int row = mActiveGrid->GetRow();
        unsigned int player;
        if (mActiveGrid == mLeftGrid) {
            player = mLeftPlayers[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer1(player);
                mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
            }
        } else if (mActiveGrid == mRightGrid) {
            player = mRightPlayers[row];
            if (player) {
                FrontendAudio::Get()->Play(163);
                mPlayerInfoBar->SetPlayer2(mRightPlayers[row]);
                mPlayerInfoBar->ShowArrows(1, mActiveGrid->GetRowCount() > 1);
            }
        }
    }
    UpdateNavBar();
    mPlayerInfoBar->SelectSide(mActiveGrid == mLeftGrid ? 0 : 1, false);
    return true;
}

// Another pair of levels or another organization was chosen: shows its two rosters.
void cFEFPromoteDemote::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mPromotionSpin) {
        if (!next) {
            if (mLevels - 1 >= 0)
                mLevels--;
            else
                mLevels = A_AND_AA;
        } else if (mLevels + 1 <= A_AND_AA) {
            mLevels++;
        } else {
            mLevels = AAA_AND_MAJORS;
        }
    } else if (spin == mOrganizationSpin) {
        mOrganization =
            lbl_8061930C->GetOrganization(cFESettings::GetTeamKey(mTeamLogos->GetIndex()));
    }
    ShowTeams();
    UpdateLists();
    ShowSelectedPlayer();
}

// The pointer picks a player.
bool cFEFPromoteDemote::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mLeftGrid) {
        if ((mLeftPick == -1 && mRightPick == -1) || mLeftPick == row || mLeftPick != -1)
            PickFromLeft(row);
        SetActiveGrid(mLeftGrid);
    } else if (element == mRightGrid) {
        if (mLeftPick == -1)
            PickFromRight(row);
        SetActiveGrid(mRightGrid);
    }
    ShowSelectedPlayer();
    return false;
}

// The player information button of the pointer: selects the row and opens or closes the bar for it.
bool cFEFPromoteDemote::Unk258(cFEElement* element, int cell, int row, int column) {
    cFEGridGroup* grid = (cFEGridGroup*)element;
    if (grid == mLeftGrid) {
        SetActiveGrid(grid);
        grid->SetRow(row);
        OnButton3(GetId());
    } else if (grid == mRightGrid) {
        SetActiveGrid(grid);
        grid->SetRow(row);
        OnButton3(GetId());
    }
    ShowSelectedPlayer();
    return false;
}

// Moves up in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the list on the left.
bool cFEFPromoteDemote::OnLeft(int pad) {
    if (mActiveGrid != mLeftGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mLeftGrid);
    return false;
}

// Goes over to the list on the right.
bool cFEFPromoteDemote::OnRight(int pad) {
    if (mActiveGrid != mRightGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mRightGrid);
    return false;
}

// Turns the pair of teams back.
bool cFEFPromoteDemote::OnPrevious(int pad) {
    mPromotionSpin->OnPrevious(true);
    return false;
}

// Stops turning the pair of teams back.
bool cFEFPromoteDemote::OnPreviousReleased(int pad) {
    mPromotionSpin->OnPreviousReleased();
    return false;
}

// Turns the pair of teams on.
bool cFEFPromoteDemote::OnNext(int pad) {
    mPromotionSpin->OnNext(true);
    return false;
}

// Stops turning the pair of teams on.
bool cFEFPromoteDemote::OnNextReleased(int pad) {
    mPromotionSpin->OnNextReleased();
    return false;
}

// Turns the organization back.
bool cFEFPromoteDemote::OnPrevious2(int pad) {
    mOrganizationSpin->OnPrevious(true);
    return false;
}

// Stops turning the organization back.
bool cFEFPromoteDemote::OnPrevious2Released(int pad) {
    mOrganizationSpin->OnPreviousReleased();
    return false;
}

// Turns the organization on.
bool cFEFPromoteDemote::OnNext2(int pad) {
    mOrganizationSpin->OnNext(true);
    return false;
}

// Stops turning the organization on.
bool cFEFPromoteDemote::OnNext2Released(int pad) {
    mOrganizationSpin->OnNextReleased();
    return false;
}

// Offers the buttons that fit the selected row and what is picked already.
void cFEFPromoteDemote::UpdateNavBar() {
    mNavBar->AddBack();
    if (mActiveGrid->GetRowCount() == 0) {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
        return;
    }
    if (IsPlayerInfoShown()) {
        mNavBar->Remove(0);
    } else {
        bool canSwap = false;
        if (mLeftPick != -1)
            canSwap = mActiveGrid != mLeftGrid;
        else if (mRightPick != -1)
            canSwap = mActiveGrid != mRightGrid;
        if (canSwap)
            mNavBar->Add(0, 16827);
        else
            mNavBar->Add(0, 16);
        bool isPicked = (mActiveGrid == mLeftGrid && mLeftPick == mActiveGrid->GetRow()) ||
                        (mActiveGrid == mRightGrid && mRightPick == mActiveGrid->GetRow());
        if (isPicked)
            mNavBar->Add(0, 15255);
    }
    mNavBar->Add(3, IsActivePlayerShown() ? 14242 : 6703);
}

// Shows the logos and names of the two teams of the organization that are compared.
void cFEFPromoteDemote::ShowTeams() {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = mOrganization;
    unsigned int majors = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    unsigned int teamAAA = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    unsigned int teamAA = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    unsigned int teamA = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    switch (mLevels) {
    case AAA_AND_MAJORS:
        mLeftLogos->SelectTeam(teamAAA, false);
        mLeftNames->SelectTeam(teamAAA, false);
        mLeftLogos2->SelectTeam(teamAAA, false);
        mRightLogos->SelectTeam(majors, false);
        mRightNames->SelectTeam(majors, false);
        mRightLogos2->SelectTeam(majors, false);
        break;
    case AA_AND_MAJORS:
        mLeftLogos->SelectTeam(teamAA, false);
        mLeftNames->SelectTeam(teamAA, false);
        mLeftLogos2->SelectTeam(teamAA, false);
        mRightLogos->SelectTeam(majors, false);
        mRightNames->SelectTeam(majors, false);
        mRightLogos2->SelectTeam(majors, false);
        break;
    case A_AND_MAJORS:
        mLeftLogos->SelectTeam(teamA, false);
        mLeftNames->SelectTeam(teamA, false);
        mLeftLogos2->SelectTeam(teamA, false);
        mRightLogos->SelectTeam(majors, false);
        mRightNames->SelectTeam(majors, false);
        mRightLogos2->SelectTeam(majors, false);
        break;
    case AA_AND_AAA:
        mLeftLogos->SelectTeam(teamAA, false);
        mLeftNames->SelectTeam(teamAA, false);
        mLeftLogos2->SelectTeam(teamAA, false);
        mRightLogos->SelectTeam(teamAAA, false);
        mRightNames->SelectTeam(teamAAA, false);
        mRightLogos2->SelectTeam(teamAAA, false);
        break;
    case A_AND_AAA:
        mLeftLogos->SelectTeam(teamA, false);
        mLeftNames->SelectTeam(teamA, false);
        mLeftLogos2->SelectTeam(teamA, false);
        mRightLogos->SelectTeam(teamAAA, false);
        mRightNames->SelectTeam(teamAAA, false);
        mRightLogos2->SelectTeam(teamAAA, false);
        break;
    case A_AND_AA:
        mLeftLogos->SelectTeam(teamA, false);
        mLeftNames->SelectTeam(teamA, false);
        mLeftLogos2->SelectTeam(teamA, false);
        mRightLogos->SelectTeam(teamAA, false);
        mRightNames->SelectTeam(teamAA, false);
        mRightLogos2->SelectTeam(teamAA, false);
        break;
    }
}

// Drops the picks and fills both lists with the healthy players of the two rosters, by position.
// The selected row stays selected if it is still there.
void cFEFPromoteDemote::UpdateLists() {
    char text[500];
    unsigned short name[32];
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = mOrganization;
    unsigned int leftTeam = 0;
    unsigned int rightTeam = 0;
    switch (mLevels) {
    case AAA_AND_MAJORS:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        break;
    case AA_AND_MAJORS:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        break;
    case A_AND_MAJORS:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        break;
    case AA_AND_AAA:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        break;
    case A_AND_AAA:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        break;
    case A_AND_AA:
        leftTeam = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
        rightTeam = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        break;
    }
    mLeftTeam = leftTeam;
    mRightTeam = rightTeam;
    if (mLeftPick != -1) {
        mLeftGrid->SetCellSelected(mLeftPick, 1, false);
        mLeftPick = -1;
    }
    if (mRightPick != -1) {
        mRightGrid->SetCellSelected(mRightPick, 1, false);
        mRightPick = -1;
    }
    int selected = mActiveGrid->GetRow();
    cPlayerList<120> players;
    ListRosterPlayers(&players, leftTeam);
    RemoveInjuredPlayers(&players, 0);
    SortByPosition(&players, 0);
    unsigned int count1 = players.GetCount();
    mLeftGrid->SetRowCount(count1, false);
    mLeftGrid->SetHighlightsRow(true);
    mLeftGrid->Init();
    mLeftPlayers[0] = 0;
    for (unsigned int i = 0; i < count1; ++i) {
        unsigned int player = players[i];
        mLeftPlayers[i] = player;
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mLeftGrid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mLeftGrid->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
        float rating = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", rating);
        mLeftGrid->SetCellText(i, 2, text, FEELEMENT_TEXT);
    }
    ListRosterPlayers(&players, rightTeam);
    RemoveInjuredPlayers(&players, 0);
    SortByPosition(&players, 0);
    unsigned int count2 = players.GetCount();
    mRightGrid->SetRowCount(count2, false);
    mRightGrid->SetHighlightsRow(true);
    mRightGrid->Init();
    mRightPlayers[0] = 0;
    for (unsigned int i = 0; i < count2; ++i) {
        unsigned int player = players[i];
        mRightPlayers[i] = player;
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mRightGrid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mRightGrid->SetCellText(i, 1, name, FEELEMENT_TEXT_BUTTON);
        float rating = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(text, "%f", rating);
        mRightGrid->SetCellText(i, 2, text, FEELEMENT_TEXT);
    }
    mRightGrid->SetHighlighted(true);
    mLeftGrid->SetHighlighted(true);
    SetActiveGrid(mActiveGrid);
    if (selected >= 0 && selected < mActiveGrid->GetRowCount())
        mActiveGrid->SetRow(selected);
}

// Fills the two panels with the selected players: the face, the happiness, the position, the name
// and the numbers of this year at the level of the team. A panel is left alone while its player is
// the same.
void cFEFPromoteDemote::ShowSelectedPlayer() {
    char text[32];
    unsigned short name[32];
    cDatabaseTableManager* tables = lbl_8061930C;
    for (int side = 0; side < 2; ++side) {
        unsigned int player;
        cFEGroup* info;
        if (side == 0) {
            player = mLeftPlayers[mLeftGrid->GetRow()];
            info = mLeftInfo;
            if (player == mLeftShown && player)
                continue;
            mLeftShown = player;
        } else {
            player = mRightPlayers[mRightGrid->GetRow()];
            info = mRightInfo;
            if (player == mRightShown && player)
                continue;
            mRightShown = player;
        }
        if (!player) {
            info->SetVisible(false);
            continue;
        }
        int set = STATS_THIS_YEAR;
        info->SetVisible(true);
        cOnDemandManager::Get()->LoadFaceByKey(info->Get("FACE", true)->AsShape(), player);
        ShowHappiness(info->Get("HAPPINESS", true)->AsGroup(), player);
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        info->Get("POSITION", true)->AsText()->SetText(GetPositionName(position));
        FormatPlayerName(name, player, FENAME_INITIAL);
        info->Get("PLAYERNAME", true)->AsText()->SetText(name);
        if (mIsFranchise) {
            switch (mLevels) {
            case AAA_AND_MAJORS:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelAAA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelMajor, 1);
                break;
            case AA_AND_MAJORS:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelAA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelMajor, 1);
                break;
            case A_AND_MAJORS:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelMajor, 1);
                break;
            case AA_AND_AAA:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelAA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelAAA, 1);
                break;
            case A_AND_AAA:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelAAA, 1);
                break;
            case A_AND_AA:
                if (side == 0)
                    set = GetLevelStatSet(kTeamLevelA, 1);
                else
                    set = GetLevelStatSet(kTeamLevelAA, 1);
                break;
            }
        }
        cFEGroup* batting = info->Get("BSTATS", true)->AsGroup();
        cFEGroup* pitching = info->Get("PSTATS", true)->AsGroup();
        if (!tables->IsPitcher(player)) {
            batting->SetVisible(true);
            pitching->SetVisible(false);
            float average =
                tables->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
            FormatAverage(text, average);
            batting->Get("AVGVAL", false)->AsText()->SetText(text);
            sprintf(text, "%d",
                    tables->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, set,
                                                ALL_STAT_SPLITS));
            batting->Get("RBIVAL", false)->AsText()->SetText(text);
            sprintf(text, "%d",
                    tables->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, ALL_STAT_SPLITS));
            batting->Get("HRVAL", false)->AsText()->SetText(text);
        } else {
            batting->SetVisible(false);
            pitching->SetVisible(true);
            int wins = tables->GetPitchingStat(PITCHING_WINS, player, set);
            int losses = tables->GetPitchingStat(PITCHING_LOSSES, player, set);
            USTR_sprintf(name, lbl_8061977C->GetText(9013), wins, losses);
            pitching->Get("WLVAL", false)->AsText()->SetText(name);
            float average = tables->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
            FormatEarnedRunAverage(text, average);
            pitching->Get("ERAVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d",
                    tables->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set,
                                                 ALL_STAT_SPLITS));
            pitching->Get("SOVAL", true)->AsText()->SetText(text);
        }
    }
}

// Picks a player from the left roster or puts the player back. With a player picked on both sides
// the two change places. While the other roster has room the player can also be moved there alone.
void cFEFPromoteDemote::PickFromLeft(int row) {
    if (mLeftPlayers[0] && mLeftPlayers[row]) {
        FrontendAudio::Get()->Play(163);
        if (mLeftPick == -1) {
            if (mRightPick == -1) {
                mLeftPick = row;
                mLeftGrid->SetCellSelected(row, 1, true);
                if (lbl_8061930C->CountTeamPlayers(mRightTeam) < MAX_ROSTER_PLAYERS)
                    AskMoveRight();
                else
                    TellSwapRight();
            } else {
                mLeftPick = row;
                AskSwap();
            }
        } else if (row == mLeftPick) {
            mLeftGrid->SetCellSelected(row, 1, false);
            mLeftPick = -1;
        } else {
            mLeftGrid->SetCellSelected(mLeftPick, 1, false);
            mLeftPick = row;
            mLeftGrid->SetCellSelected(row, 1, true);
            TellSwapRight();
        }
    }
}

// The same for the right roster.
void cFEFPromoteDemote::PickFromRight(int row) {
    if (mRightPlayers[0] && mRightPlayers[row]) {
        FrontendAudio::Get()->Play(163);
        if (mRightPick == -1) {
            if (mLeftPick == -1) {
                mRightPick = row;
                mRightGrid->SetCellSelected(row, 1, true);
                if (lbl_8061930C->CountTeamPlayers(mLeftTeam) < MAX_ROSTER_PLAYERS)
                    AskMoveLeft();
                else
                    TellSwapLeft();
            } else {
                mRightPick = row;
                AskSwap();
            }
        } else if (row == mRightPick) {
            mRightGrid->SetCellSelected(row, 1, false);
            mRightPick = -1;
        } else {
            mRightGrid->SetCellSelected(mRightPick, 1, false);
            mRightPick = row;
            mRightGrid->SetCellSelected(row, 1, true);
            TellSwapLeft();
        }
    }
}

// Lets the players of the two rows change teams, and fills the lists again.
void cFEFPromoteDemote::SwapPlayers(int leftRow, int rightRow) {
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = mOrganization;
    unsigned int leftPlayer = mLeftPlayers[leftRow];
    unsigned int rightPlayer = mRightPlayers[rightRow];
    unsigned int majors = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    unsigned int teamAAA = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    unsigned int teamAA = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    unsigned int teamA = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    switch (mLevels) {
    case AAA_AND_MAJORS:
        tables->RemoveTeamPlayer(teamAAA, leftPlayer);
        tables->AddTeamPlayer(teamAAA, rightPlayer);
        tables->RemoveTeamPlayer(majors, rightPlayer);
        tables->AddTeamPlayer(majors, leftPlayer);
        break;
    case AA_AND_MAJORS:
        tables->RemoveTeamPlayer(teamAA, leftPlayer);
        tables->AddTeamPlayer(teamAA, rightPlayer);
        tables->RemoveTeamPlayer(majors, rightPlayer);
        tables->AddTeamPlayer(majors, leftPlayer);
        break;
    case A_AND_MAJORS:
        tables->RemoveTeamPlayer(teamA, leftPlayer);
        tables->AddTeamPlayer(teamA, rightPlayer);
        tables->RemoveTeamPlayer(majors, rightPlayer);
        tables->AddTeamPlayer(majors, leftPlayer);
        break;
    case AA_AND_AAA:
        tables->RemoveTeamPlayer(teamAA, leftPlayer);
        tables->AddTeamPlayer(teamAA, rightPlayer);
        tables->RemoveTeamPlayer(teamAAA, rightPlayer);
        tables->AddTeamPlayer(teamAAA, leftPlayer);
        break;
    case A_AND_AAA:
        tables->RemoveTeamPlayer(teamA, leftPlayer);
        tables->AddTeamPlayer(teamA, rightPlayer);
        tables->RemoveTeamPlayer(teamAAA, rightPlayer);
        tables->AddTeamPlayer(teamAAA, leftPlayer);
        break;
    case A_AND_AA:
        tables->RemoveTeamPlayer(teamA, leftPlayer);
        tables->AddTeamPlayer(teamA, rightPlayer);
        tables->RemoveTeamPlayer(teamAA, rightPlayer);
        tables->AddTeamPlayer(teamAA, leftPlayer);
        break;
    }
    mLeftGrid->SetCellSelected(leftRow, 1, false);
    mRightGrid->SetCellSelected(rightRow, 1, false);
    mLeftPick = -1;
    mRightPick = -1;
    UpdateLists();
    ShowSelectedPlayer();
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFEFPromoteDemote::SetActiveGrid(cFEGridGroup* grid) {
    mLeftGrid->SetHighlighted(false);
    mRightGrid->SetHighlighted(false);
    mActiveGrid = grid;
    grid->SetHighlighted(true);
    if (grid == mLeftGrid) {
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mRightGrid) {
        mPlayerInfoBar->SelectSide(1, false);
    }
    UpdateNavBar();
}

// Whether the player information bar is open for the list that is used now.
bool cFEFPromoteDemote::IsActivePlayerShown() {
    if (mActiveGrid == mLeftGrid && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mRightGrid && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFEFPromoteDemote::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Asks whether the two picked players should change places. Both lists wait for the answer.
void cFEFPromoteDemote::AskSwap() {
    unsigned short text[300];
    unsigned short leftName[32];
    unsigned short rightName[32];
    DatabaseLocaleResources* locale = lbl_8061977C;
    mLeftGrid->SetEnabled(false);
    mRightGrid->SetEnabled(false);
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    FormatPlayerName(leftName, mLeftPlayers[mLeftPick], 0);
    FormatPlayerName(rightName, mRightPlayers[mRightPick], 0);
    switch (mLevels) {
    case AAA_AND_MAJORS:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16311), rightName,
                     locale->GetText(16312));
        break;
    case AA_AND_MAJORS:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16311), rightName,
                     locale->GetText(16313));
        break;
    case A_AND_MAJORS:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16311), rightName,
                     locale->GetText(23066));
        break;
    case AA_AND_AAA:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16312), rightName,
                     locale->GetText(16313));
        break;
    case A_AND_AAA:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16312), rightName,
                     locale->GetText(23066));
        break;
    case A_AND_AA:
        USTR_sprintf(text, locale->GetText(16831), leftName, locale->GetText(16313), rightName,
                     locale->GetText(23066));
        break;
    }
    popup->Set(this, OnMoveAnswer, MayNotLeave, text, 2, -1, 1, locale->GetText(9950),
               locale->GetText(9951), 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question whether to move the players: with no the last pick is taken back.
void cFEFPromoteDemote::OnMoveAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPromoteDemote* screen = (cFEFPromoteDemote*)owner;
    screen->mLeftGrid->SetEnabled(true);
    screen->mRightGrid->SetEnabled(true);
    if (!choice) {
        screen->SwapPlayers(screen->mLeftPick, screen->mRightPick);
    } else if (screen->mActiveGrid == screen->mLeftGrid) {
        screen->mLeftPick = -1;
    } else {
        screen->mRightPick = -1;
    }
}

// Asks whether to move the picked player of the left club to the other level of the organization.
void cFEFPromoteDemote::AskMoveRight() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = lbl_8061930C->GetTeamLevel(mRightTeam);
    int levelText = level == kTeamLevelMajor ? 16311
                    : level == kTeamLevelAAA ? 15330
                    : level == kTeamLevelAA  ? 15331
                                             : 23066;
    FormatPlayerName(name, mLeftPlayers[mLeftPick], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20250), name, lbl_8061977C->GetText(levelText));
    popup->Set(this, OnMoveRightAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
               lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// Asks whether to move the picked player of the right club to the other level of the organization.
void cFEFPromoteDemote::AskMoveLeft() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = lbl_8061930C->GetTeamLevel(mLeftTeam);
    int levelText = level == kTeamLevelMajor ? 16311
                    : level == kTeamLevelAAA ? 15330
                    : level == kTeamLevelAA  ? 15331
                                             : 23066;
    FormatPlayerName(name, mRightPlayers[mRightPick], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20251), name, lbl_8061977C->GetText(levelText));
    popup->Set(this, OnMoveLeftAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
               lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question of AskMoveRight: with yes the player moves, with no the pick is
// dropped.
void cFEFPromoteDemote::OnMoveRightAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPromoteDemote* screen = (cFEFPromoteDemote*)owner;
    if (!choice) {
        screen->mLeftGrid->SetCellSelected(screen->mLeftPick, 1, false);
        screen->mLeftPick = -1;
    } else if (choice == 1) {
        cDatabaseTableManager* tables = lbl_8061930C;
        unsigned int player = screen->mLeftPlayers[screen->mLeftPick];
        tables->RemoveTeamPlayer(screen->mLeftTeam, player);
        tables->AddTeamPlayer(screen->mRightTeam, player);
        screen->mLeftGrid->SetCellSelected(screen->mLeftPick, 1, false);
        screen->mLeftPick = -1;
        screen->UpdateLists();
        screen->ShowSelectedPlayer();
    }
}

// The answer to the question of AskMoveLeft: with yes the player moves, with no the pick is
// dropped.
void cFEFPromoteDemote::OnMoveLeftAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPromoteDemote* screen = (cFEFPromoteDemote*)owner;
    if (!choice) {
        screen->mRightGrid->SetCellSelected(screen->mRightPick, 1, false);
        screen->mRightPick = -1;
    } else if (choice == 1) {
        cDatabaseTableManager* tables = lbl_8061930C;
        unsigned int player = screen->mRightPlayers[screen->mRightPick];
        tables->RemoveTeamPlayer(screen->mRightTeam, player);
        tables->AddTeamPlayer(screen->mLeftTeam, player);
        screen->mRightGrid->SetCellSelected(screen->mRightPick, 1, false);
        screen->mRightPick = -1;
        screen->UpdateLists();
        screen->ShowSelectedPlayer();
    }
}

// Shows a message with the level of the right team and the picked player of the left one.
void cFEFPromoteDemote::TellSwapRight() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = lbl_8061930C->GetTeamLevel(mRightTeam);
    int levelText = level == kTeamLevelMajor ? 16311
                    : level == kTeamLevelAAA ? 15330
                    : level == kTeamLevelAA  ? 15331
                                             : 23066;
    FormatPlayerName(name, mLeftPlayers[mLeftPick], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20252), lbl_8061977C->GetText(levelText), name);
    popup->Set(this, OnLeftNoticeClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
               0);
    popup->Open();
}

// Shows a message with the level of the left team and the picked player of the right one.
void cFEFPromoteDemote::TellSwapLeft() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = lbl_8061930C->GetTeamLevel(mLeftTeam);
    int levelText = level == kTeamLevelMajor ? 16311
                    : level == kTeamLevelAAA ? 15330
                    : level == kTeamLevelAA  ? 15331
                                             : 23066;
    FormatPlayerName(name, mRightPlayers[mRightPick], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20252), lbl_8061977C->GetText(levelText), name);
    popup->Set(this, OnRightNoticeClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0,
               0, 0);
    popup->Open();
}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::OnLeftNoticeClosed(int choice, cFEMenuScreen* owner) {}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::OnRightNoticeClosed(int choice, cFEMenuScreen* owner) {}

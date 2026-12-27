#include "common/frontend/screens/fefteambudget.h"

#include "common/clamp.h"
#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fetbplayerinfo.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

enum COMMAND {
    COMMAND_BACK,
    COMMAND_CONTRACT,
    COMMAND_OPEN_INFO,
    COMMAND_CLOSE_INFO,
    COMMAND_SORT
};

// Columns of the list. The first marks a player whose contract is over.
enum COLUMN {
    COLUMN_EXPIRED,
    COLUMN_POSITION,
    COLUMN_NAME,
    COLUMN_OVERALL,
    COLUMN_CONTRACT,
    COLUMN_UNK5 // OnNavBar asks for it, but the list has no such column.
};

// The player of a row of the list.
static inline const int& GetRowPlayer(const int* players, int row) { return players[row]; }

// Has no state of its own.
cFEFTeamBudget::cFEFTeamBudget(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Finds out which list is asked for and opens it with the level, the order and the player it was
// left with.
void cFEFTeamBudget::OnEnter() {
    cFEMenuScreen::OnEnter();
    ClearPlayers();
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    if (cFESettings::Get()->mStamp == FE_STAMP_PAYROLL_RE_SIGN)
        mList = LIST_EXPIRED;
    else if (cFESettings::Get()->mStamp == FE_STAMP_PAYROLL_SIGN_ROOKIES)
        mList = LIST_ROOKIES;
    else
        mList = LIST_ALL;
    cFEManager* manager = cFEManager::Get();
    int titleId = 6411;
    manager->FindScreen("FTOPBAR")->SetVisible(false);
    switch (mList) {
    case LIST_ROOKIES:
        break;
    case LIST_ALL:
        titleId = 6895;
        break;
    case LIST_EXPIRED:
        titleId = 7060;
        break;
    }
    cFEText* title = slide->GetType(FEELEMENT_TEXT, true)->AsText();
    title->SetTextId(titleId);
    PlaceTitle(title, slide->GetType(FEELEMENT_SHAPE, true)->AsShape());
    mCell = Get("CELL", true)->AsGridGroup();
    mBudget = Get("BUDGET", true)->AsText();
    mPayroll = Get("PAYROLL", true)->AsText();
    mBank = Get("BANK", true)->AsText();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mTbPlayerInfo = (cFETbPlayerInfo*)cFEManager::Get()->GetScreen("TBPLAYERINFO");
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->Get("LEAGUE", true)->AsTextList();
    Get("COST", true)->SetVisible(mList == LIST_ALL);
    Get("ASKING", true)->SetVisible(mList != LIST_ALL);
    Get("BLACKBAR", true)->SetVisible(cFESettings::Get()->IsDynasty());
    if (mList == LIST_ROOKIES) {
        mLeagueSpin->SetEnabled(false);
        mLeagueSpin->SetVisible(false);
    }
    if (mList == LIST_EXPIRED)
        mLeagueList->SetIndex(cFESettings::Get()->mData.mExpiredLevel);
    else if (mList == LIST_ALL)
        mLeagueList->SetIndex(cFESettings::Get()->mData.mPayrollLevel);
    else
        mLeagueList->SetTeamKey(cFESettings::Get()->mData.mBudgetTeam);
    ShowPlayers();
    ShowMoney();
    mSortColumn = cFESettings::Get()->mData.mBudgetSortColumn;
    mSortDescending = cFESettings::Get()->mData.mBudgetSortDescending;
    if (mSortColumn == COLUMN_POSITION)
        mCell->SortRows(COLUMN_NAME, !mSortDescending, mPlayers);
    mCell->SortRows(mSortColumn, mSortDescending, mPlayers);
    mCell->SetRow(0);
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    UpdateNavBar();
    int row = cFESettings::Get()->mData.mUnk500;
    if (row == -1)
        row = 0;
    mCell->SetRow(MAX(mCell->GetRowCount() - 1, 0) < row ? MAX(mCell->GetRowCount() - 1, 0) : row);
    MarkEntered();
}

// Offers what can be done with a player, as long as there is one.
void cFEFTeamBudget::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    if (mPlayers[0]) {
        mNavBar->Add(0, 14322, COMMAND_CONTRACT);
        mNavBar->Add(3, 6703, COMMAND_OPEN_INFO);
        mNavBar->Add(2, 8218, COMMAND_SORT);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
}

// Has nothing of its own to put away.
void cFEFTeamBudget::OnExit() {
    cFEMenuScreen::OnExit();
}

// Remembers the row, the level and the order of the list.
void cFEFTeamBudget::OnExited() {
    {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mUnk500 = mCell->GetRow();
    }
    {
        cFEScreenData& data = cFESettings::Get()->mData;
        data.mBudgetTeam = cFESettings::GetTeamKey(mLeagueList->GetIndex());
    }
    cFESettings::Get()->mData.mBudgetSortColumn = mSortColumn;
    cFESettings::Get()->mData.mBudgetSortDescending = mSortDescending;
}

// Another player was selected: shows the player.
void cFEFTeamBudget::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (mPlayerInfoBar->GetPlayer1())
            mPlayerInfoBar->SetPlayer1(mPlayers[mCell->GetRow()]);
        ShowPlayer();
    }
}

// Moves up in the list of players.
bool cFEFTeamBudget::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEFTeamBudget::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks a player and opens the player's card.
bool cFEFTeamBudget::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mCell) {
        mCell->SetRow(row);
        OnNavBar(COMMAND_OPEN_INFO, 0);
    }
    return false;
}

// Goes back, goes to a player's contract, opens and closes the bar with a player's details, or
// sorts the list by the selected column.
void cFEFTeamBudget::OnNavBar(int command, int pad) {
    cFEScreenName screen;
    switch (command) {
    case COMMAND_BACK:
        mCell->SetRow(0);
        if (mList == LIST_EXPIRED)
            cFESettings::Get()->mData.mExpiredLevel = 4;
        else if (mList == LIST_ALL)
            cFESettings::Get()->mData.mPayrollLevel = 4;
        mSortColumn = COLUMN_OVERALL;
        mSortDescending = true;
        screen = "BACK";
        cFEManager::Get()->GoToScreen(screen.mText, this);
        break;
    case COMMAND_CONTRACT: {
        unsigned int player = GetRowPlayer(mPlayers, mCell->GetRow());
        cFESettings::Get()->mData.mContractPlayer = player;
        screen = "PLAYERCONTRACT";
        cFEManager::Get()->GoToScreen(screen.mText, this);
        break;
    }
    case COMMAND_OPEN_INFO: {
        int statSet = 1;
        mCell->SetHighlighted(true);
        bool isRookie = mList == LIST_ROOKIES;
        unsigned int player = GetRowPlayer(mPlayers, mCell->GetRow());
        unsigned int team = gDatabase->GetPlayerTeam(player);
        if (team)
            statSet = GetLevelStatSet(gDatabase->GetTeamLevel(team), 1);
        mPlayerInfoBar->ShowPlayers(player, 0, false, statSet, 0, isRookie, true, false, true,
                                    false);
        mPlayerInfoBar->ShowArrows(0, mCell->GetRowCount() > 1);
        mNavBar->Add(3, 14242, COMMAND_CLOSE_INFO);
        FrontendAudio::Get()->Play(163);
        if (mLeagueSpin->IsVisible())
            mLeagueSpin->SetEnabled(false);
        break;
    }
    case COMMAND_CLOSE_INFO:
        mPlayerInfoBar->SetPlayer1(0);
        mNavBar->Add(3, 6703, COMMAND_OPEN_INFO);
        FrontendAudio::Get()->Play(163);
        if (mLeagueSpin->IsVisible())
            mLeagueSpin->SetEnabled(true);
        break;
    case COMMAND_SORT:
        if (mCell->GetColumn() == mSortColumn)
            mSortDescending = !mSortDescending;
        else
            mSortDescending =
                mCell->GetColumn() == COLUMN_OVERALL || mCell->GetColumn() == COLUMN_UNK5;
        mSortColumn = mCell->GetColumn();
        FrontendAudio::Get()->Play(163);
        ShowPlayers();
        if (mSortColumn == COLUMN_POSITION)
            mCell->SortRows(COLUMN_NAME, !mSortDescending, mPlayers);
        mCell->SortRows(mSortColumn, mSortDescending, mPlayers);
        mCell->SetRow(0);
        mCell->SetColumn(mSortColumn);
        break;
    }
}

// Forgets the players of the list, but only as many as one level can have.
void cFEFTeamBudget::ClearPlayers() {
    for (int i = 0; i < MAX_LEVEL_PLAYERS; i++)
        mPlayers[i] = 0;
}

// Lists the players of another level.
void cFEFTeamBudget::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagueSpin) {
        if (mList == LIST_EXPIRED) {
            cFEScreenData& data = cFESettings::Get()->mData;
            data.mExpiredLevel = mLeagueList->GetIndex();
        } else if (mList == LIST_ALL) {
            cFEScreenData& data = cFESettings::Get()->mData;
            data.mPayrollLevel = mLeagueList->GetIndex();
        }
        int column = mCell->GetColumn();
        ShowPlayers();
        UpdateNavBar();
        if (mSortColumn == COLUMN_POSITION)
            mCell->SortRows(COLUMN_NAME, !mSortDescending, mPlayers);
        mCell->SortRows(mSortColumn, mSortDescending, mPlayers);
        mCell->SetRow(0);
        mCell->SetColumn(column);
    }
}

// Fills the list with the players of a level, or of all, and what each earns or asks for. Players
// whose contract is over are marked.
void cFEFTeamBudget::ShowPlayers() {
    float overall;
    char text[104];
    unsigned short name[100];
    cDatabaseTableManager* tables = gDatabase;
    int isWholeOrganization = 0;
    unsigned int team = 0;
    unsigned int organization = tables->GetLabelRowWord(0);
    switch (mLeagueList->GetIndex()) {
    case 0:
        team = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        break;
    case 1:
        team = tables->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        break;
    case 2:
        team = tables->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        break;
    case 3:
        team = tables->ReadPayloadIntByKey(ORG_TEAM_A, organization);
        break;
    case 4:
        isWholeOrganization = 1;
        break;
    default:
        isWholeOrganization = 1;
        break;
    }
    int count = 0;
    ClearPlayers();
    {
        cPlayerList<120> players;
        switch (mList) {
        case LIST_ROOKIES: {
            int round = 0;
            cPlayerDraft* draft = cSeason::Get()->GetDraft();
            int turn = cSeason::Get()->GetDraftTurns()->Find(
                tables->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
            while (draft->GetPick(turn, round)) {
                if (!draft->IsPickSigned(turn, round))
                    mPlayers[count++] = draft->GetPick(turn, round);
                ++round;
            }
            break;
        }
        case LIST_ALL: {
            if (isWholeOrganization)
                ListOrganizationPlayers(&players, organization);
            else
                ListTeamPlayers(&players, team);
            count = 0;
            for (int i = 0; i < (int)players.GetCount(); ++i) {
                mPlayers[i] = players[i];
                ++count;
            }
            break;
        }
        case LIST_EXPIRED: {
            if (isWholeOrganization)
                ListOrganizationPlayers(&players, organization);
            else
                ListTeamPlayers(&players, team);
            count = 0;
            for (int i = 0; i < (int)players.GetCount(); ++i) {
                unsigned int player = players[i];
                if (!tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player))
                    mPlayers[count++] = player;
            }
            break;
        }
        }
    }
    mHasExpired = 0;
    if (count) {
        cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
        mCell->SetRowCount(count, false);
        mCell->Init();
        for (int row = 0; row < count; ++row) {
            int column = 0;
            unsigned int player = GetRowPlayer(mPlayers, row);
            if (mList == LIST_ROOKIES) {
                mCell->SetCellText(row, column++, " ", FEELEMENT_TEXT);
            } else {
                sprintf(text, "%s",
                        !tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) ? "!"
                                                                                             : " ");
                mCell->SetCellText(row, column++, text, FEELEMENT_TEXT);
            }
            int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
            mCell->SetCellText(row, column++, GetPositionName(position), FEELEMENT_TEXT);
            FormatPlayerName(name, player, FENAME_INITIAL);
            mCell->SetCellText(row, column++, name, FEELEMENT_TEXT);
            overall = GetOverallRating(GetPlayerOverall(player, 0));
            sprintf(text, "%f", overall);
            mCell->SetCellText(row, column++, text, FEELEMENT_TEXT);
            float salary;
            unsigned int years;
            int role;
            if (mList != LIST_ALL) {
                demands->Ask(team, player, &salary, &years, &role, 0, 0);
            } else {
                years = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
                if (!years)
                    mHasExpired = 1;
                salary =
                    tables->GetSalary(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
            }
            unsigned short money[64];
            unsigned short line[128];
            FormatMillions(money, salary);
            USTR_sprintf(line, gLocale->GetText(14493), years, money);
            mCell->SetCellText(row, column++, line, FEELEMENT_TEXT);
        }
        mCell->SetHighlighted(true);
        mCell->SetEnabled(true);
        mCell->SetVisible(true);
    } else {
        mCell->SetHighlighted(false);
        mCell->SetEnabled(false);
        mCell->SetVisible(false);
    }
    mCell->SetColumn(COLUMN_NAME);
    ShowPlayer();
}

// Whether a contract has to fit in what the club has left. A franchise can be played without.
static inline bool UsesBudget(cDatabaseTableManager* tables) {
    return cFESettings::Get()->IsFranchise() && tables->GetSavedGameOptions()->mUsesBudget == 1;
}

// Shows the budget, the payroll and the money that is left. In a franchise without budgets only the
// payroll has a figure.
void cFEFTeamBudget::ShowMoney() {
    unsigned short text[100];
    cDatabaseTableManager* tables = gDatabase;
    bool usesBudget = UsesBudget(tables);
    unsigned int organization = tables->GetLabelRowWord(0);
    if (usesBudget) {
        float budget = tables->GetBudget(organization);
        FormatMoney(text, budget, 0, 3);
        mBudget->SetText(text);
    } else {
        mBudget->SetTextId(6731);
    }
    float payroll = tables->GetPayroll(organization);
    FormatMoney(text, payroll, 0, 3);
    mPayroll->SetText(text);
    if (usesBudget) {
        float money = tables->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        mBank->SetText(text);
    } else {
        mBank->SetTextId(6731);
    }
}

// Shows the selected player's details beside the list.
void cFEFTeamBudget::ShowPlayer() {
    unsigned int player = GetRowPlayer(mPlayers, mCell->GetRow());
    mTbPlayerInfo->ShowPlayer(player, true, ALL_STAT_SPLITS, true, mList == LIST_ROOKIES, 0, 0);
}

// The selection in the list of players is lit only while the screen has the controller.
void cFEFTeamBudget::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Moves left in the list of players.
bool cFEFTeamBudget::OnLeft(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnLeftReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the list of players.
bool cFEFTeamBudget::OnRight(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the list of players stops scrolling.
bool cFEFTeamBudget::OnRightReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Turns the league back.
bool cFEFTeamBudget::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEFTeamBudget::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEFTeamBudget::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEFTeamBudget::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}

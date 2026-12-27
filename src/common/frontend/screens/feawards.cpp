#include "common/frontend/screens/feawards.h"

#include "common/database/awards.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The pages of the player bar that are shown for the player.
enum { PAGE_BATTER_STATS = 20273, PAGE_PITCHER_STATS = 20274 };

// The text for each award, and another that nothing reads.
sAwardName sAwardNames[] = {
    {17550, 17062}, {17551, 17063}, {17552, 17064}, {17553, 17065}, {17554, 17066}, {17555, 17067},
    {17556, 17068}, {17557, 17069}, {17558, 17070}, {17559, 17071}, {17561, 17073}
};

// The categories of each award, in the order of eAwardRow.
sAwardRow gAwardRows[AWARD_ROW_COUNT] = {
    {HONOR_ENTRY_WORLD_SERIES_MVP, CATEGORY_NONE, 1, 1},
    {HONOR_ENTRY_LEAGUE_SERIES, CATEGORY_AMERICAN, 0, 11},
    {HONOR_ENTRY_LEAGUE_SERIES, CATEGORY_NATIONAL, 0, 11},
    {HONOR_ENTRY_MVP, CATEGORY_AMERICAN, 1, 2},
    {HONOR_ENTRY_MVP, CATEGORY_NATIONAL, 1, 3},
    {HONOR_ENTRY_CY_YOUNG, CATEGORY_AMERICAN, 1, 5},
    {HONOR_ENTRY_CY_YOUNG, CATEGORY_NATIONAL, 1, 5},
    {HONOR_ENTRY_ROOKIE, CATEGORY_AMERICAN, 1, 7},
    {HONOR_ENTRY_ROOKIE, CATEGORY_NATIONAL, 1, 7},
    {HONOR_ENTRY_RELIEVER, CATEGORY_AMERICAN, 1, 9},
    {HONOR_ENTRY_RELIEVER, CATEGORY_NATIONAL, 1, 9},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_DH, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_C, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_1B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_2B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_3B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_SS, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_OF1, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_OF2, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_AMERICAN_OF3, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_P, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_C, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_1B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_2B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_3B, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_SS, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_OF1, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_OF2, 1, 10},
    {HONOR_ENTRY_SILVER_SLUGGER, CATEGORY_NATIONAL_OF3, 1, 10},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_P, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_C, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_1B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_2B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_3B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_SS, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_OF1, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_OF2, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_AMERICAN_OF3, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_P, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_C, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_1B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_2B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_3B, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_SS, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_OF1, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_OF2, 1, 8},
    {HONOR_ENTRY_GOLD_GLOVE, CATEGORY_NATIONAL_OF3, 1, 8},
    {HONOR_ENTRY_ALL_STAR_MVP, CATEGORY_NONE, 1, 6}
};

// Lists every award once; no winner is known yet.
cFEAwards::cFEAwards(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPlayoffRound = -1;
    mMenu = 0;
    mAwardSpin = 0;
    mCategorySpin = 0;
    mAwardNames = 0;
    mCategoryList = 0;
    mAwardPicture = 0;
    mRecord = 0;
    mPlayerInfoBar = 0;
    mAwardCount = 0;
    for (int i = 0; i < AWARD_ROW_COUNT; i++) {
        bool found = false;
        int award = gAwardRows[i].mAward;
        for (int j = 0; j < mAwardCount; j++) {
            if (mAwards[j] == award) {
                found = true;
                break;
            }
        }
        if (!found) {
            mAwards[mAwardCount] = award;
            mAwardCount++;
        }
    }
    for (int row = 0; row < AWARD_ROW_COUNT; row++)
        mWinners[row] = 0;
}

// Lists the awards. Once the playoffs are on, those of the regular season give way to those of the
// playoffs.
void cFEAwards::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->FindScreen("PLAYERINFOBAR");
    mMenu = GetPath("MENU")->AsGridGroup();
    mAwardSpin = mMenu->GetPath("X0Y0/SG")->AsSpinGroup();
    mCategorySpin = mMenu->GetPath("X0Y1/SG")->AsSpinGroup();
    mAwardNames = mAwardSpin->GetPath("AWARDNAMES")->AsTextList();
    mCategoryList = mCategorySpin->GetPath("CATEGORY")->AsTextList();
    mAwardPicture = GetPath("AWARDPIC/AWARD")->AsShape();
    mTeamInfo = Get("TEAMINFO", true)->AsGroup();
    mTeamLogo = mTeamInfo->Get("TEAMLOGO", true)->AsShapeList();
    mBigTeamLogo = mTeamInfo->Get("BIGTEAMLOGO", true)->AsShapeList();
    mTeamBar = mTeamInfo->Get("TEAMBAR", true)->AsShapeList();
    mRecord = Get("WLRECORD", true)->AsText();
    mPlayoffRound = GetPlayoffRound(kTeamLevelMajor);
    mAwardNames->Clear();
    for (int i = 0; i < mAwardCount; i++) {
        int award = mAwards[i];
        if (mPlayoffRound <= PLAYOFF_ROUND_NONE) {
            if (award == HONOR_ENTRY_WORLD_SERIES_MVP || award == HONOR_ENTRY_LEAGUE_SERIES)
                continue;
        } else if (award != HONOR_ENTRY_WORLD_SERIES_MVP && award != HONOR_ENTRY_LEAGUE_SERIES) {
            continue;
        }
        mAwardNames->Add(sAwardNames[award].mName, award);
    }
    mAwardNames->SetIndex(0);
    if (mPlayoffRound > PLAYOFF_ROUND_NONE) {
        Get("TITLE", true)->AsText()->SetTextId(14425);
        mTeamInfo->Get("TEXT", true)->AsText()->SetTextId(9920);
    }
    cFEText* title = Get("TITLE", true)->AsText();
    PlaceTitle(title, Get("SH2", true)->AsShape());
    UpdateAwards();
    ShowWinner();
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU) {
        if (mPlayoffRound > PLAYOFF_ROUND_NONE)
            navBar->AddAccept();
        navBar->AddBack();
    } else {
        navBar->AddAccept();
    }
}

// Stops loading pictures.
void cFEAwards::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Another award or another kind of award was chosen: shows its winners.
void cFEAwards::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mAwardSpin) {
        UpdateAwards();
        ShowWinner();
    } else if (spin == mCategorySpin) {
        ShowWinner();
    }
}

// Moves left in the menu.
bool cFEAwards::OnLeft(int pad) {
    mMenu->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEAwards::OnLeftReleased(int pad) {
    mMenu->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEAwards::OnRight(int pad) {
    mMenu->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEAwards::OnRightReleased(int pad) {
    mMenu->OnRightReleased();
    return true;
}

// Moves up in the menu.
bool cFEAwards::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEAwards::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEAwards::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEAwards::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Goes on. When the awards were opened from the menu that needs an award to be shown.
bool cFEAwards::OnAccept(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU) {
        if (mPlayoffRound > PLAYOFF_ROUND_NONE)
            cFEManager::Get()->GoToNextScreen(this);
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Leaves the screen; that only works when the awards were opened from the menu.
bool cFEAwards::OnBack(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Lists the categories of the chosen award, if it has any: the leagues, or their positions.
void cFEAwards::UpdateAwards() {
    int count = 0;
    mCategoryList->Clear();
    int award = mAwardNames->GetValue();
    for (int i = 0; i < AWARD_ROW_COUNT; i++) {
        if (gAwardRows[i].mAward == award) {
            int category = gAwardRows[i].mCategory;
            if (category != CATEGORY_NONE) {
                count++;
                int text = 0;
                switch (category) {
                case CATEGORY_NONE:
                    text = 9;
                    break;
                case CATEGORY_AMERICAN:
                    text = 4580;
                    break;
                case CATEGORY_NATIONAL:
                    text = 4590;
                    break;
                case CATEGORY_3:
                    text = 12012;
                    break;
                case CATEGORY_4:
                    text = 12011;
                    break;
                case CATEGORY_5:
                    text = 12010;
                    break;
                case CATEGORY_6:
                    text = 12015;
                    break;
                case CATEGORY_7:
                    text = 12014;
                    break;
                case CATEGORY_8:
                    text = 12013;
                    break;
                case CATEGORY_AMERICAN_P:
                    text = 17562;
                    break;
                case CATEGORY_AMERICAN_DH:
                    text = 17563;
                    break;
                case CATEGORY_AMERICAN_C:
                    text = 17564;
                    break;
                case CATEGORY_AMERICAN_1B:
                    text = 17565;
                    break;
                case CATEGORY_AMERICAN_2B:
                    text = 17566;
                    break;
                case CATEGORY_AMERICAN_3B:
                    text = 17567;
                    break;
                case CATEGORY_AMERICAN_SS:
                    text = 17568;
                    break;
                case CATEGORY_AMERICAN_OF1:
                    text = 17569;
                    break;
                case CATEGORY_AMERICAN_OF2:
                    text = 17570;
                    break;
                case CATEGORY_AMERICAN_OF3:
                    text = 17571;
                    break;
                case CATEGORY_NATIONAL_P:
                    text = 17572;
                    break;
                case CATEGORY_NATIONAL_C:
                    text = 17573;
                    break;
                case CATEGORY_NATIONAL_1B:
                    text = 17574;
                    break;
                case CATEGORY_NATIONAL_2B:
                    text = 17575;
                    break;
                case CATEGORY_NATIONAL_3B:
                    text = 17576;
                    break;
                case CATEGORY_NATIONAL_SS:
                    text = 17577;
                    break;
                case CATEGORY_NATIONAL_OF1:
                    text = 17578;
                    break;
                case CATEGORY_NATIONAL_OF2:
                    text = 17579;
                    break;
                case CATEGORY_NATIONAL_OF3:
                    text = 17580;
                    break;
                }
                mCategoryList->Add(text, category);
            }
        }
    }
    if (count)
        mCategoryList->SetIndex(0);
    mCategorySpin->SetVisible(count > 0);
    mMenu->SetCellEnabled(1, 0, count > 0);
}

// Shows the club that won the chosen award with its record in the playoffs, or the player with his
// club, and the picture of the award.
void cFEAwards::ShowWinner() {
    int row = GetSelectedRow();
    FindWinnerOnce(row);
    int isPlayer = gAwardRows[row].mIsPlayer;
    int picture = gAwardRows[row].mPicture;
    mAwardPicture->SetVisible(false);
    cOnDemandManager::Get()->LoadAward(mAwardPicture, picture);
    cFEGroup* playerTeam = Get("TEAMID", true)->AsGroup();
    if (isPlayer == 0) {
        char text[20];
        mTeamInfo->SetVisible(true);
        unsigned int team = mWinners[row];
        mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, false, true, false);
        playerTeam->SetVisible(false);
        SetTeam(team);
        sprintf(text, "%d-%d",
                (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1),
                (int)gDatabase->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 1));
        mRecord->SetText(text);
    } else if (isPlayer == 1) {
        mTeamInfo->SetVisible(false);
        unsigned int player = mWinners[row];
        mPlayerInfoBar->ShowPlayers(0, player, false, STATS_THIS_YEAR, 0, 0, false, true, true,
                                    false);
        if (IsPitcher(0, NO_TEAM_SIDE, player) && row != AWARD_ROW_NATIONAL_SLUGGER_P) {
            mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, PAGE_PITCHER_STATS);
            mPlayerInfoBar->OnBeginFrame();
            mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, PAGE_PITCHER_STATS);
            mPlayerInfoBar->OnBeginFrame();
        } else {
            mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, PAGE_BATTER_STATS);
            mPlayerInfoBar->OnBeginFrame();
            mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, PAGE_BATTER_STATS);
            mPlayerInfoBar->OnBeginFrame();
        }
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        unsigned int team = gDatabase->GetPlayerTeam(player);
        cFEShapeList* logo = playerTeam->Get("TEAMLOGO", true)->AsShapeList();
        cFETextList* name = playerTeam->Get("TEAMNAME", true)->AsTextList();
        cFETextList* shadow = playerTeam->Get("TEAMNAMESHD", true)->AsTextList();
        if (team) {
            playerTeam->SetVisible(true);
            logo->SelectTeam(team, false);
            name->SelectTeam(team, false);
            shadow->SelectTeam(team, false);
        } else {
            playerTeam->SetVisible(false);
        }
    }
}

// The row of the award and the category that are chosen, or the first one when none fits.
int cFEAwards::GetSelectedRow() {
    int category = CATEGORY_NONE;
    int award = mAwardNames->GetValue();
    if (mCategoryList->GetCount() > 0)
        category = mCategoryList->GetValue();
    for (int row = 0; row < AWARD_ROW_COUNT; row++) {
        int rowCategory = gAwardRows[row].mCategory;
        if (gAwardRows[row].mAward == award && rowCategory == category)
            return row;
    }
    return 0;
}

// Looks up who won an award, unless that was done before.
void cFEAwards::FindWinnerOnce(int row) {
    if (!mWinners[row])
        mWinners[row] = FindWinner(row);
}

// Gives the logos and the bar of the screen the team of the winner.
void cFEAwards::SetTeam(int team) {
    mTeamLogo->SelectTeam(team, false);
    mBigTeamLogo->SelectTeam(team, false);
    mTeamBar->SelectTeam(team, false);
}

// Looks up who won an award: the club, or the player.
int cFEAwards::FindWinner(int row) {
    cSeasonAwards* awards = cSeason::Get()->GetAwards();
    switch (row) {
    case AWARD_ROW_WORLD_SERIES_MVP: {
        cPlayoffSeries series;
        ListPlayoffSeries(PLAYOFF_ROUND_FINAL, &series, 1, kTeamLevelMajor);
        unsigned int loser = 0;
        return awards->PickTeamMVP(series.GetWinner(&loser));
    }
    case AWARD_ROW_AMERICAN_SERIES:
    case AWARD_ROW_NATIONAL_SERIES: {
        int index = 0;
        unsigned int loser = 0;
        cPlayoffSeries series[2];
        ListPlayoffSeries(PLAYOFF_ROUND_LEAGUE, series, 2, kTeamLevelMajor);
        index = row == AWARD_ROW_AMERICAN_SERIES ? 0 : 1;
        return series[index].GetWinner(&loser);
    }
    case AWARD_ROW_AMERICAN_MVP:
    case AWARD_ROW_NATIONAL_MVP:
        return awards->GetWinner(AWARD_MVP,
                                 row == AWARD_ROW_AMERICAN_MVP ? LEAGUE_AMERICAN : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_CY_YOUNG:
    case AWARD_ROW_NATIONAL_CY_YOUNG:
        return awards->GetWinner(AWARD_CY_YOUNG,
                                 row == AWARD_ROW_AMERICAN_CY_YOUNG ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_ROOKIE:
    case AWARD_ROW_NATIONAL_ROOKIE:
        return awards->GetWinner(AWARD_ROOKIE,
                                 row == AWARD_ROW_AMERICAN_ROOKIE ? LEAGUE_AMERICAN
                                                                  : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_RELIEVER:
    case AWARD_ROW_NATIONAL_RELIEVER:
        return awards->GetWinner(AWARD_RELIEVER,
                                 row == AWARD_ROW_AMERICAN_RELIEVER ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_DH:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_DH, LEAGUE_AMERICAN, 0);
    case AWARD_ROW_AMERICAN_SLUGGER_C:
    case AWARD_ROW_NATIONAL_SLUGGER_C:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_C,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_C ? LEAGUE_AMERICAN
                                                                     : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_1B:
    case AWARD_ROW_NATIONAL_SLUGGER_1B:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_1B,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_1B ? LEAGUE_AMERICAN
                                                                      : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_2B:
    case AWARD_ROW_NATIONAL_SLUGGER_2B:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_2B,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_2B ? LEAGUE_AMERICAN
                                                                      : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_3B:
    case AWARD_ROW_NATIONAL_SLUGGER_3B:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_3B,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_3B ? LEAGUE_AMERICAN
                                                                      : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_SS:
    case AWARD_ROW_NATIONAL_SLUGGER_SS:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_SS,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_SS ? LEAGUE_AMERICAN
                                                                      : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_OF1:
    case AWARD_ROW_NATIONAL_SLUGGER_OF1:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_OF,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_OF1 ? LEAGUE_AMERICAN
                                                                       : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_SLUGGER_OF2:
    case AWARD_ROW_NATIONAL_SLUGGER_OF2:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_OF,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_OF2 ? LEAGUE_AMERICAN
                                                                       : LEAGUE_NATIONAL,
                                 1);
    case AWARD_ROW_AMERICAN_SLUGGER_OF3:
    case AWARD_ROW_NATIONAL_SLUGGER_OF3:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_OF,
                                 row == AWARD_ROW_AMERICAN_SLUGGER_OF3 ? LEAGUE_AMERICAN
                                                                       : LEAGUE_NATIONAL,
                                 2);
    case AWARD_ROW_NATIONAL_SLUGGER_P:
        return awards->GetWinner(AWARD_SILVER_SLUGGER_P, LEAGUE_NATIONAL, 0);
    case AWARD_ROW_AMERICAN_GLOVE_P:
    case AWARD_ROW_NATIONAL_GLOVE_P:
        return awards->GetWinner(AWARD_GOLD_GLOVE_P,
                                 row == AWARD_ROW_AMERICAN_GLOVE_P ? LEAGUE_AMERICAN
                                                                   : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_C:
    case AWARD_ROW_NATIONAL_GLOVE_C:
        return awards->GetWinner(AWARD_GOLD_GLOVE_C,
                                 row == AWARD_ROW_AMERICAN_GLOVE_C ? LEAGUE_AMERICAN
                                                                   : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_1B:
    case AWARD_ROW_NATIONAL_GLOVE_1B:
        return awards->GetWinner(AWARD_GOLD_GLOVE_1B,
                                 row == AWARD_ROW_AMERICAN_GLOVE_1B ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_2B:
    case AWARD_ROW_NATIONAL_GLOVE_2B:
        return awards->GetWinner(AWARD_GOLD_GLOVE_2B,
                                 row == AWARD_ROW_AMERICAN_GLOVE_2B ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_3B:
    case AWARD_ROW_NATIONAL_GLOVE_3B:
        return awards->GetWinner(AWARD_GOLD_GLOVE_3B,
                                 row == AWARD_ROW_AMERICAN_GLOVE_3B ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_SS:
    case AWARD_ROW_NATIONAL_GLOVE_SS:
        return awards->GetWinner(AWARD_GOLD_GLOVE_SS,
                                 row == AWARD_ROW_AMERICAN_GLOVE_SS ? LEAGUE_AMERICAN
                                                                    : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_OF1:
    case AWARD_ROW_NATIONAL_GLOVE_OF1:
        return awards->GetWinner(AWARD_GOLD_GLOVE_OF,
                                 row == AWARD_ROW_AMERICAN_GLOVE_OF1 ? LEAGUE_AMERICAN
                                                                     : LEAGUE_NATIONAL,
                                 0);
    case AWARD_ROW_AMERICAN_GLOVE_OF2:
    case AWARD_ROW_NATIONAL_GLOVE_OF2:
        return awards->GetWinner(AWARD_GOLD_GLOVE_OF,
                                 row == AWARD_ROW_AMERICAN_GLOVE_OF2 ? LEAGUE_AMERICAN
                                                                     : LEAGUE_NATIONAL,
                                 1);
    case AWARD_ROW_AMERICAN_GLOVE_OF3:
    case AWARD_ROW_NATIONAL_GLOVE_OF3:
        return awards->GetWinner(AWARD_GOLD_GLOVE_OF,
                                 row == AWARD_ROW_AMERICAN_GLOVE_OF3 ? LEAGUE_AMERICAN
                                                                     : LEAGUE_NATIONAL,
                                 2);
    case AWARD_ROW_ALL_STAR_MVP:
        return awards->GetWinner(AWARD_ALL_STAR_GAME, 0, 0);
    }
    return 0;
}

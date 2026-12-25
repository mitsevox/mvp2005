#include "common/frontend/screens/feindcareerstats.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasenodetree.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerposition.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/febatpitchstats.h"

#include <stdio.h>
#include <string.h>

// Starts with nothing looked up or chosen.
cFEIndCareerStats::cFEIndCareerStats(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPlayerInfoBar = 0;
    mNavBar = 0;
    mUnk154 = -1;
    mUnk158 = 0;
}

// Looks up the bar with the player's details.
void cFEIndCareerStats::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Shows the career of the player that the career statistics went on with, and in a franchise the
// player's happiness beside it.
void cFEIndCareerStats::OnEnter() {
    cFEMenuScreen::OnEnter();
    mPlayer = cFESettings::Get()->mData.mEditedPlayer;
    cFEBatPitchStats* stats = (cFEBatPitchStats*)cFEManager::Get()->GetScreen("BATPITCHSTATS");
    mCell = Get("CELL", true)->AsGridGroup();
    stats->ShowCareer(mPlayer, true);
    if (cFESettings::Get()->IsFranchise()) {
        stats->Get("HAPPINESS", true)->SetVisible(true);
        ShowHappiness(stats->Get("HAPPINESS", true)->AsGroup(), mPlayer);
    } else {
        stats->Get("HAPPINESS", true)->SetVisible(false);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->Add(3, 6703, COMMAND_SHOW_INFO);
    mNavBar = navBar;
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, OnPlayerInfoClosed, 0, false, true,
                                false, false);
    mPlayerInfoBar->ShowArrows(0, false);
    mPlayerInfoBar->ShowArrows(1, false);
    UpdateList(1);
}

// Has nothing of its own to put away.
void cFEIndCareerStats::OnExit() {
    cFEMenuScreen::OnExit();
}

// Leaves the screen or runs one of the two commands for the selected player.
void cFEIndCareerStats::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        Leave();
        break;
    case COMMAND_SORT_COLUMN:
        SortBySelected();
        break;
    case COMMAND_SHOW_INFO:
        TogglePlayerInfo();
        break;
    }
}

// Moves left in the table, unless the player information bar is up.
bool cFEIndCareerStats::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the table stops scrolling.
bool cFEIndCareerStats::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the table, unless the player information bar is up.
bool cFEIndCareerStats::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the table stops scrolling.
bool cFEIndCareerStats::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Moves up in the list of seasons.
bool cFEIndCareerStats::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the list of seasons stops scrolling.
bool cFEIndCareerStats::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the list of seasons.
bool cFEIndCareerStats::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the list of seasons stops scrolling.
bool cFEIndCareerStats::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// The pointer picks a season and opens the player information bar. The first row holds the
// headings.
bool cFEIndCareerStats::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == mCell && row > 0) {
        mCell->SetRow(row);
        OnNavBar(COMMAND_SHOW_INFO, GetId());
    }
    return false;
}

// Lists the seasons with a row for each club that the player was with, the ones in the minor
// leagues marked, and the career in the majors in the last row. A year without a club has no row.
void cFEIndCareerStats::UpdateList(int unused) {
    int rowCount = 2;
    bool isPitcher = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION,
                                                         mPlayer) == POSITION_PITCHER ||
                     lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION,
                                                         mPlayer) == POSITION_RELIEVER;
    unsigned short years[40];
    int yearCount = lbl_8061930C->GetNodeTree()->CollectSortedAttachmentKeys(mPlayer, years);
    unsigned int teams[10];
    int lastYear = years[0] - 1;
    for (int i = 0; i < yearCount; i++) {
        int year = years[i];
        if (year != lastYear + 1) {
            year = lastYear + 1;
            i--;
        }
        rowCount += lbl_8061930C->GetNodeTree()->CollectRelatedKeys(mPlayer, (unsigned short)year,
                                                                    teams);
        lastYear = year;
    }
    mCell->SetRowCount(rowCount, false);
    if (isPitcher)
        mCell->SetColumnCount(10, false);
    else
        mCell->SetColumnCount(10, false);
    mCell->Init();
    mCell->SetCellValue(0, 0, 9042, FEELEMENT_TEXT);
    mCell->SetCellValue(0, 1, 3311, FEELEMENT_TEXT);
    if (isPitcher) {
        mCell->SetCellValue(0, 2, 6542, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 3, 6525, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 4, 6500, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 5, 6501, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 6, 6519, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 7, 6509, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 8, 6521, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 9, 6522, FEELEMENT_TEXT);
    } else {
        mCell->SetCellValue(0, 2, 6542, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 3, 6557, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 4, 6551, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 5, 6506, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 6, 6507, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 7, 6558, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 8, 6550, FEELEMENT_TEXT);
        mCell->SetCellValue(0, 9, 6508, FEELEMENT_TEXT);
    }
    int row = 1;
    lastYear = years[0] - 1;
    for (int i = 0; i < yearCount; i++) {
        int year = years[i];
        if (year != lastYear + 1) {
            year = lastYear + 1;
            i--;
        }
        int teamCount =
            lbl_8061930C->GetNodeTree()->CollectRelatedKeys(mPlayer, (unsigned short)year, teams);
        for (int j = 0; j < teamCount; j++) {
            char text[32];
            bool isMinors = false;
            if (teams[j] != 0)
                isMinors = lbl_8061930C->GetTeamLevel(teams[j]) != kTeamLevelMajor;
            sprintf(text, "%d", year);
            mCell->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
            mCell->SetCellSelected(row, 0, isMinors);
            if (teams[j] == 0)
                strcpy(text, "---");
            else
                lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, teams[j], text);
            mCell->SetCellText(row, 1, text, FEELEMENT_TEXT_BUTTON);
            mCell->SetCellSelected(row, 1, isMinors);
            DatabaseTreeAttachmentPayload numbers;
            if (isPitcher) {
                lbl_8061930C->GetNodeTree()->ReadAttachmentKind2(mPlayer, (unsigned short)year,
                                                                 teams[j], numbers);
                sprintf(text, "%d", numbers.mPitching.mGames);
                mCell->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 2, isMinors);
                sprintf(text, "%d.%d", numbers.mPitching.mInnings, numbers.mPitching.mOuts);
                mCell->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 3, isMinors);
                sprintf(text, "%d", numbers.mPitching.mWins);
                mCell->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 4, isMinors);
                sprintf(text, "%d", numbers.mPitching.mLosses);
                mCell->SetCellText(row, 5, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 5, isMinors);
                sprintf(text, "%d", numbers.mPitching.mSaves);
                mCell->SetCellText(row, 6, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 6, isMinors);
                float earnedRuns = numbers.mPitching.mEarnedRuns;
                float innings =
                    numbers.mPitching.mInnings + numbers.mPitching.mOuts * (1.0f / 3.0f);
                float average = innings != 0.0f ? earnedRuns * 9.0f / innings : 0.0f;
                FormatEarnedRunAverage(text, average);
                mCell->SetCellText(row, 7, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 7, isMinors);
                sprintf(text, "%d", numbers.mPitching.mStrikeouts);
                mCell->SetCellText(row, 8, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 8, isMinors);
                sprintf(text, "%d", numbers.mPitching.mWalks);
                mCell->SetCellText(row, 9, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 9, isMinors);
            } else {
                lbl_8061930C->GetNodeTree()->ReadAttachmentKind1(mPlayer, (unsigned short)year,
                                                                 teams[j], numbers);
                sprintf(text, "%d", numbers.mBatting.mGames);
                mCell->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 2, isMinors);
                sprintf(text, "%d", numbers.mBatting.mAtBats);
                mCell->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 3, isMinors);
                sprintf(text, "%d", numbers.mBatting.mHits);
                mCell->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 4, isMinors);
                float average = (float)numbers.mBatting.mHits / (float)numbers.mBatting.mAtBats;
                FormatAverage(text, average);
                mCell->SetCellText(row, 5, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 5, isMinors);
                sprintf(text, "%d", numbers.mBatting.mHomeRuns);
                mCell->SetCellText(row, 6, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 6, isMinors);
                sprintf(text, "%d", numbers.mBatting.mRunsBattedIn);
                mCell->SetCellText(row, 7, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 7, isMinors);
                sprintf(text, "%d", numbers.mBatting.mRuns);
                mCell->SetCellText(row, 8, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 8, isMinors);
                sprintf(text, "%d", numbers.mBatting.mSteals);
                mCell->SetCellText(row, 9, text, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellSelected(row, 9, isMinors);
            }
            row++;
        }
        lastYear = year;
    }
    mCell->SetCellValue(row, 0, 14166, FEELEMENT_TEXT_BUTTON);
    mCell->SetCellValue(row, 1, 8233, FEELEMENT_TEXT_BUTTON);
    if (isPitcher) {
        char text[32];
        sprintf(text, "%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_PITCHER_GAMES, mPlayer));
        mCell->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d.%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_INNINGS, mPlayer),
                lbl_8061930C->ReadExtendedTailIntByKey(CAREER_OUTS, mPlayer));
        mCell->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_WINS, mPlayer));
        mCell->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_LOSSES, mPlayer));
        mCell->SetCellText(row, 5, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_SAVES, mPlayer));
        mCell->SetCellText(row, 6, text, FEELEMENT_TEXT_BUTTON);
        float earnedRuns = lbl_8061930C->ReadExtendedTailIntByKey(CAREER_EARNED_RUNS, mPlayer);
        float innings = lbl_8061930C->ReadExtendedTailIntByKey(CAREER_INNINGS, mPlayer)
            + lbl_8061930C->ReadExtendedTailIntByKey(CAREER_OUTS, mPlayer) * (1.0f / 3.0f);
        float average = innings != 0.0f ? earnedRuns * 9.0f / innings : 0.0f;
        FormatEarnedRunAverage(text, average);
        mCell->SetCellText(row, 7, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d",
                lbl_8061930C->ReadExtendedTailIntByKey(CAREER_PITCHER_STRIKEOUTS, mPlayer));
        mCell->SetCellText(row, 8, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadExtendedTailIntByKey(CAREER_PITCHER_WALKS, mPlayer));
        mCell->SetCellText(row, 9, text, FEELEMENT_TEXT_BUTTON);
    } else {
        char text[32];
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_GAMES, mPlayer));
        mCell->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_AT_BATS, mPlayer));
        mCell->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_HITS, mPlayer));
        mCell->SetCellText(row, 4, text, FEELEMENT_TEXT_BUTTON);
        float average = lbl_8061930C->ReadAuxiliaryTailFloatByKey(CAREER_BATTING_AVERAGE, mPlayer);
        FormatAverage(text, average);
        mCell->SetCellText(row, 5, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_HOME_RUNS, mPlayer));
        mCell->SetCellText(row, 6, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d",
                lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_RUNS_BATTED_IN, mPlayer));
        mCell->SetCellText(row, 7, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_RUNS, mPlayer));
        mCell->SetCellText(row, 8, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", lbl_8061930C->ReadAuxiliaryTailIntByKey(CAREER_STEALS, mPlayer));
        mCell->SetCellText(row, 9, text, FEELEMENT_TEXT_BUTTON);
    }
    mCell->SetHighlighted(true);
}

// The seasons can not be sorted: nothing to do.
void cFEIndCareerStats::SortByColumn(int column) {}

// Leaves the button alone.
bool cFEIndCareerStats::OnPointer(cFEElement* element, int cell, int row, int column) {
    return false;
}

// Nothing to do.
void cFEIndCareerStats::OnGridMove(cFEGridGroup* grid) {}

// Leaves the screen.
void cFEIndCareerStats::Leave() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Asks for the seasons to be sorted by the selected column.
void cFEIndCareerStats::SortBySelected() {
    SortByColumn(Get("CELL", true)->AsGridGroup()->GetColumn());
    FrontendAudio::Get()->Play(163);
}

// Opens the player information bar with the player, or closes it.
void cFEIndCareerStats::TogglePlayerInfo() {
    if (!mPlayerInfoBar->GetPlayer2()) {
        mPlayerInfoBar->SetPlayer2(mPlayer);
        mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_RIGHT, false);
        mNavBar->Add(3, 14242, COMMAND_SHOW_INFO);
        mCell->SetEnabled(false);
    } else {
        mPlayerInfoBar->SetPlayer2(0);
        mNavBar->Add(3, 6703, COMMAND_SHOW_INFO);
        mCell->SetEnabled(true);
    }
    FrontendAudio::Get()->Play(163);
}

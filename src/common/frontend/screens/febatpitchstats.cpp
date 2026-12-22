#include "common/frontend/screens/febatpitchstats.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The parts are found in Init.
cFEBatPitchStats::cFEBatPitchStats(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mName = 0;
    mFace = 0;
    mPitcherStats = 0;
    mBatterStats = 0;
    mBatter = 0;
    mPitcher = 0;
    mLogo = 0;
    Hide();
}

// Finds the parts of the layout.
void cFEBatPitchStats::Init() {
    cFEMenuScreen::Init();
    mBatter = Get("BATTER", true)->AsGroup();
    mPitcher = Get("PITCHER", true)->AsGroup();
    mName = GetPath("COMMON/NAME")->AsText();
    mFace = GetPath("COMMON/FACE")->AsShape();
    mPitcherStats = mPitcher->Get("STATS", true)->AsGridGroup();
    mBatterStats = mBatter->Get("STATS", true)->AsGridGroup();
    mLogo = GetPath("COMMON/TEAMLOGO")->AsShapeList();
    mFace->SetVisible(false);
}

// Shows a player with the numbers of one year.
void cFEBatPitchStats::Show(unsigned int player, int showFullName, int set, int split,
                            int asBatter) {
    Show(player, showFullName, set, split, 0, asBatter);
}

// Shows a player with the numbers of a whole career.
void cFEBatPitchStats::ShowCareer(unsigned int player, int showFullName) {
    Show(player, showFullName, STATS_THIS_YEAR, ALL_STAT_SPLITS, 1, 0);
}

// Writes a number in the next row.
void cFEBatPitchStats::AddRow(cFEGridGroup* grid, int* row, int value) {
    char text[100];
    sprintf(text, "%d", value);
    grid->SetCellText(*row, 0, text, FEELEMENT_TEXT);
    (*row)++;
}

// Shows a player: a pitcher's record, or a batter's. A pitcher can be shown as a batter.
void cFEBatPitchStats::Show(unsigned int player, int showFullName, int set, int split, int isCareer,
                            int asBatter) {
    char text[100];
    unsigned short name[100];
    float average;
    cDatabaseTableManager* database = lbl_8061930C;
    if (!player) {
        Hide();
        return;
    }
    if (showFullName)
        FormatPlayerName(name, player, FENAME_NUMBER_LAST | FENAME_POSITION);
    else
        FormatPlayerName(name, player, FENAME_INITIAL | FENAME_NUMBER_LAST | FENAME_POSITION);
    mName->SetText(name);
    cOnDemandManager::Get()->LoadFaceByKey(mFace, player);
    unsigned int team = database->GetPlayerTeam(player);
    if (team == 0) {
        mLogo->SetVisible(false);
    } else {
        mLogo->SelectTeam(team, false);
        mLogo->SetVisible(true);
    }
    if (database->IsPitcher(player) && !asBatter) {
        int row = 0;
        int value;
        average = 0.0f;
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_PITCHER_GAMES, player);
        else
            value = database->GetPitchingStat(PITCHING_GAMES, player, set);
        AddRow(mPitcherStats, &row, value);
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_SAVES, player);
        else
            value = database->GetPitchingStat(PITCHING_SAVES, player, set);
        AddRow(mPitcherStats, &row, value);
        if (isCareer)
            average = database->ReadExtendedTailIntByKey(CAREER_INNINGS, player) +
                      database->ReadExtendedTailIntByKey(CAREER_OUTS, player) * 0.1f;
        else
            average = database->GetPitchingStat(PITCHING_INNINGS, player, set) +
                      database->GetPitchingStat(PITCHING_OUTS, player, set) * 0.1f;
        sprintf(text, "%.1f", average);
        mPitcherStats->SetCellText(row, 0, text, FEELEMENT_TEXT);
        row++;
        if (isCareer)
            average = database->ReadExtendedTailFloatByKey(CAREER_EARNED_RUN_AVERAGE, player);
        else
            average = database->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
        FormatEarnedRunAverage(text, average);
        mPitcherStats->SetCellText(row, 0, text, FEELEMENT_TEXT);
        row++;
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_WINS, player);
        else
            value = database->GetPitchingStat(PITCHING_WINS, player, set);
        AddRow(mPitcherStats, &row, value);
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_PITCHER_STRIKEOUTS, player);
        else
            value = database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, split);
        AddRow(mPitcherStats, &row, value);
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_LOSSES, player);
        else
            value = database->GetPitchingStat(PITCHING_LOSSES, player, set);
        AddRow(mPitcherStats, &row, value);
        if (isCareer)
            value = database->ReadExtendedTailIntByKey(CAREER_PITCHER_WALKS, player);
        else
            value = database->GetPitchingSplitStat(PITCHING_WALKS, player, set, split);
        AddRow(mPitcherStats, &row, value);
        mBatter->SetVisible(false);
        mPitcher->SetVisible(true);
    } else {
        int row = 0;
        int value;
        average = 0.0f;
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_GAMES, player);
        else
            value = database->GetBattingStat(BATTING_GAMES, player, set);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_HITS, player);
        else
            value = database->GetBattingAverage(BATTING_HITS, player, set, split);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_AT_BATS, player);
        else
            value = database->GetBattingAverage(BATTING_AT_BATS, player, set, split);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_RUNS_BATTED_IN, player);
        else
            value = database->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, set, split);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            average = database->ReadAuxiliaryTailFloatByKey(CAREER_BATTING_AVERAGE, player);
        else
            average = database->GetBattingAverage(BATTING_AVERAGE, player, set, split);
        FormatAverage(text, average);
        mBatterStats->SetCellText(row, 0, DropLeadingZero(text), FEELEMENT_TEXT);
        row++;
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_HOME_RUNS, player);
        else
            value = database->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, split);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_RUNS, player);
        else
            value = database->GetBattingStat(BATTING_RUNS, player, set);
        AddRow(mBatterStats, &row, value);
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_STEALS, player);
        else
            value = database->GetBattingStat(BATTING_STEALS, player, set);
        AddRow(mBatterStats, &row, value);
        mBatter->SetVisible(true);
        mPitcher->SetVisible(false);
    }
    ShowHappiness(Get("HAPPINESS", true)->AsGroup(), player);
    SetVisible(true);
}

// Hides the window.
void cFEBatPitchStats::Hide() {
    SetVisible(false);
}

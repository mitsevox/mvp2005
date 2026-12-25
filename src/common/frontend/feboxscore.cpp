// feboxscore.cpp: writes the box score of a game. See feboxscore.h.
#include "common/frontend/feboxscore.h"

#include "common/database/databaselocale.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"
#include "common/render/native_render_api.h"

#include <stdio.h>
#include <string.h>

// The most rows either table can have, and the longest line of notes.
enum { MAX_BOXSCORE_ROWS = 250, MAX_NOTE_LENGTH = 62 };

// Two columns of the table with the numbers: the one the title of the table stands in, and the last.
enum { BOXSCORE_COLUMN_TITLE = 4, BOXSCORE_COLUMN_AVERAGE = 8 };

// The columns of what the batters did, with what the club has altogether.
struct cBattingColumn {
    int mStat;
    int mColumn;
    int mTotal;
    int mIsAverage; // the statistic is kept with the averages
};
static cBattingColumn sBattingColumns[6] = {
    { BATTING_AT_BATS, 2, 0, 1 },
    { BATTING_RUNS, 3, 0, 0 },
    { BATTING_HITS, 4, 0, 1 },
    { BATTING_RUNS_BATTED_IN, 5, 0, 0 },
    { BATTING_WALKS, 6, 0, 0 },
    { BATTING_STRIKEOUTS, 7, 0, 0 },
};

// A statistic that has a line of notes, with the text in front of it.
struct cBoxScoreNote {
    int mStat;
    int mTextId;
};

// Which of the four sets of pitching statistics a column takes its number from.
enum ePitchingColumnKind {
    PITCHINGCOLUMN_STAT,
    PITCHINGCOLUMN_AVERAGE,
    PITCHINGCOLUMN_SPLIT_STAT,
    PITCHINGCOLUMN_SPLIT_AVERAGE
};

struct cPitchingColumn {
    int mStat;
    int mColumn;
    int mKind;
};

// Nothing to show yet.
cFEBoxScore::cFEBoxScore()
{
    mNames = 0;
    mCells = 0;
    mGame = 0;
    mIsRecorded = 1;
    mRow = 0;
    mIsSingleGame = 0;
    mIsTournament = 0;
    mIsAllStarGame = 0;
    mRound = -1;
    mSideCount = 0;
}

// The tables belong to the screen.
cFEBoxScore::~cFEBoxScore()
{
}

// Finds out what kind of game it is and gets both tables ready. The line of dashes is shorter when the
// picture has 720 lines.
void cFEBoxScore::Init(cFEGridGroup* names, cFEGridGroup* cells, cBackend* game, int isRecorded)
{
    mNames = names;
    mCells = cells;
    mGame = game;
    mRow = 0;
    mIsRecorded = isRecorded;
    mIsSingleGame = !cFESettings::Get()->IsFranchise();
    mIsTournament = cFESettings::Get()->IsTournament();
    mIsAllStarGame = game->IsSeasonAllStarGame();
    int dashes;
    if (cFEManager::Get()->GetInGame()) {
        mRound = cFESettings::Get()->mSeries.mRound;
        dashes = 100;
        if (gRenderManager->GetTargetHeight() == 720)
            dashes = 83;
    } else {
        if (cFESettings::Get()->IsFranchise()) {
            if (cSeason::Get()->IsRegularSeason())
                mRound = -1;
            else if (cSeason::Get()->IsPlayoffs())
                mRound = 5;
        }
        dashes = 102;
        if (gRenderManager->GetTargetHeight() == 720)
            dashes = 84;
    }
    for (int i = 0; i < dashes; i++)
        mDashes[i] = '-';
    mDashes[dashes] = 0;
    names->SetRowCount(MAX_BOXSCORE_ROWS, false);
    names->SetTextCapacity(120);
    names->Init();
    cells->SetRowCount(MAX_BOXSCORE_ROWS, false);
    cells->SetTextCapacity(15);
    cells->Init();
}

// Empties both tables and goes back to the first row.
void cFEBoxScore::Clear()
{
    cFEGridGroup* names = mNames;
    cFEGridGroup* cells = mCells;
    int row;
    int column;
    names->SetRowCount(MAX_BOXSCORE_ROWS, false);
    cells->SetRowCount(MAX_BOXSCORE_ROWS, false);
    for (row = 0; row < names->GetRowCount(); row++) {
        for (column = 0; column < names->GetColumnCount(); column++)
            names->SetCellText(row, column, "", FEELEMENT_TEXT);
    }
    for (row = 0; row < cells->GetRowCount(); row++) {
        for (column = 0; column < cells->GetColumnCount(); column++)
            cells->SetCellText(row, column, "", FEELEMENT_TEXT);
    }
    mRow = 0;
}

// Cuts both tables off below the last row and shows the first one.
void cFEBoxScore::Finish()
{
    cFEGridGroup* names = mNames;
    cFEGridGroup* cells = mCells;
    names->SetRowCount(mRow, false);
    names->SetRow(0);
    cells->SetRowCount(mRow, false);
    cells->SetRow(0);
    cells->SetHighlighted(true);
}

// Writes a line for every batter of a club, in the order they came up, and what they have together.
// Somebody listed in the pitcher's place who is no pitcher was a pinch hitter.
void cFEBoxScore::ShowBatters(int side)
{
    char text[200];
    unsigned short name[200];
    cFEGridGroup* names = mNames;
    cFEGridGroup* cells = mCells;
    cInGameTeam* team = mGame->GetTeam(side);
    int& row = mRow;
    int column;
    for (int i = 0; i < 6; i++)
        sBattingColumns[i].mTotal = 0;

    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;
    team->GetName(text);
    names->SetCellText(row, 0, text, FEELEMENT_TEXT);
    cells->SetCellText(row, BOXSCORE_COLUMN_TITLE, lbl_8061977C->GetText(0x3754), FEELEMENT_TEXT);
    if (!mIsSingleGame && !mIsAllStarGame) {
        if (mIsTournament)
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x39EB), FEELEMENT_TEXT);
        else if (mRound > -1)
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x3A69), FEELEMENT_TEXT);
        else
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x3755), FEELEMENT_TEXT);
    }
    row++;
    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;
    names->SetCellText(row, 0, lbl_8061977C->GetText(0xCF9), FEELEMENT_TEXT);
    cells->SetCellText(row, 1, lbl_8061977C->GetText(0x1976), FEELEMENT_TEXT);
    cells->SetCellText(row, 2, lbl_8061977C->GetText(0x199D), FEELEMENT_TEXT);
    cells->SetCellText(row, 3, lbl_8061977C->GetText(0x1996), FEELEMENT_TEXT);
    cells->SetCellText(row, 4, lbl_8061977C->GetText(0x1997), FEELEMENT_TEXT);
    cells->SetCellText(row, 5, lbl_8061977C->GetText(0x199E), FEELEMENT_TEXT);
    cells->SetCellText(row, 6, lbl_8061977C->GetText(0x200D), FEELEMENT_TEXT);
    cells->SetCellText(row, 7, lbl_8061977C->GetText(0x200C), FEELEMENT_TEXT);
    cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x196A), FEELEMENT_TEXT);
    row++;
    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;

    int count = team->mBattersUsedCount;
    for (int i = 0; i < count; i++) {
        int player = team->mBattersUsed[(unsigned char)i].mPlayerID;
        int index = team->FindRosterIndex(player, 1);
        FormatPlayerName(name, mGame, side, player, FENAME_INITIAL);
        names->SetCellText(row, 0, name, FEELEMENT_TEXT);
        int position = team->mBattersUsed[(unsigned char)i].mPosition;
        if (position == POSITION_PITCHER) {
            int ownPosition = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_PRIMARY_POSITION, index);
            if (ownPosition == POSITION_PITCHER || ownPosition == POSITION_RELIEVER)
                USTR_frombytes(name, (const unsigned char*)"P");
            else
                USTR_frombytes(name, (const unsigned char*)"PH");
        } else {
            USTR_frombytes(name, (const unsigned char*)GetPositionName(position));
        }
        cells->SetCellText(row, 1, name, FEELEMENT_TEXT);
        for (column = 0; column < 6; column++) {
            if (sBattingColumns[column].mIsAverage == 1) {
                int value = (int)team->GetBattingSplitAverage(sBattingColumns[column].mStat, index,
                                                          ALL_STAT_SPLITS, STATS_THIS_GAME);
                sBattingColumns[column].mTotal += value;
                sprintf(text, "%d", value);
            } else {
                int value;
                if (column == 1)
                    value = team->GetBattingStat(sBattingColumns[column].mStat, index, STATS_THIS_GAME);
                else
                    value = team->GetBattingSplitStat(sBattingColumns[column].mStat, index, ALL_STAT_SPLITS,
                                                      STATS_THIS_GAME);
                sBattingColumns[column].mTotal += value;
                sprintf(text, "%d", value);
            }
            cells->SetCellText(row, sBattingColumns[column].mColumn, text, FEELEMENT_TEXT);
        }
        float average = 0.0f;
        if (mIsSingleGame || mIsAllStarGame)
            average = team->GetBattingSplitAverage(BATTING_AVERAGE, index, ALL_STAT_SPLITS, STATS_THIS_GAME);
        else if (!mIsRecorded || cFESettings::Get()->IsFranchise())
            average = team->GetSeasonBattingSplitAverage(BATTING_AVERAGE, index, ALL_STAT_SPLITS);
        else
            average = team->GetBattingSplitAverage(BATTING_AVERAGE, index, ALL_STAT_SPLITS, STATS_SEASON);
        FormatAverage(text, average);
        USTR_frombytes(name, (const unsigned char*)text);
        cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, name, FEELEMENT_TEXT);
        row++;
    }

    row++;
    USTR_strcpy(name, lbl_8061977C->GetText(0x3756));
    AppendText(name, ":");
    names->SetCellText(row, 0, name, FEELEMENT_TEXT);
    for (column = sBattingColumns[0].mColumn; column <= sBattingColumns[5].mColumn; column++) {
        sprintf(text, "%d", sBattingColumns[column - 2].mTotal);
        cells->SetCellText(row, column, text, FEELEMENT_TEXT);
    }
    row += 2;
}

// Writes the notes about a club's doubles, triples, home runs, runs batted in and sacrifices: who had
// them, how many in this game, and in brackets how many in the season.
void cFEBoxScore::ShowExtraBaseHits(int side)
{
    unsigned short line[200];
    unsigned short name[200];
    cFEGridGroup* names = mNames;
    cInGameTeam* team = mGame->GetTeam(side);
    int& row = mRow;
    USTR_strcpy(line, lbl_8061977C->GetText(0xC83));
    AppendText(line, ":");
    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
    row++;
    cBoxScoreNote notes[6] = {
        { BATTING_DOUBLES, 0x200A }, { BATTING_TRIPLES, 0x200B },
        { BATTING_HOME_RUNS, 0x196B }, { BATTING_RUNS_BATTED_IN, 0x199E },
        { BATTING_SACRIFICE_FLIES, 0x19A0 }, { BATTING_SACRIFICE_BUNTS, 0x199F },
    };
    int count = team->mBattersUsedCount;
    for (int note = 0; note < 6; note++) {
        int players = 0;
        USTR_strcpy(line, lbl_8061977C->GetText(notes[note].mTextId));
        AppendText(line, ": ");
        for (int i = 0; i < count; i++) {
            int player = team->mBattersUsed[(unsigned char)i].mPlayerID;
            int index = team->FindRosterIndex(player, 1);
            int stat = notes[note].mStat;
            int value = team->GetBattingSplitStat(stat, index, ALL_STAT_SPLITS, STATS_THIS_GAME);
            if (value > 0) {
                players++;
                if (players > 1)
                    AppendText(line, ", ");
                FormatPlayerName(name, mGame, side, player, FENAME_INITIAL);
                int season;
                if (mIsSingleGame || mIsAllStarGame)
                    season = value;
                else if (cFESettings::Get()->IsFranchise())
                    season = team->GetSeasonBattingSplitStat(stat, index, ALL_STAT_SPLITS);
                else
                    season = team->GetBattingSplitStat(stat, index, ALL_STAT_SPLITS, STATS_SEASON);
                char thisGame[20] = " ";
                char thisSeason[20] = "";
                char numbers[20];
                if (value > 1)
                    sprintf(thisGame, " %d", value);
                if (!mIsSingleGame && !mIsAllStarGame && season > 0)
                    sprintf(thisSeason, " (%d)", season);
                sprintf(numbers, "%s%s", thisGame, thisSeason);
                AppendText(name, numbers);
                if (USTR_strlen(line) + USTR_strlen(name) > MAX_NOTE_LENGTH) {
                    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
                    USTR_strcpy(line, name);
                    row++;
                } else {
                    AppendText(line, name);
                }
            }
        }
        if (players > 0) {
            names->SetCellText(row, 0, line, FEELEMENT_TEXT);
            row++;
        }
    }
    row++;
}

// Writes the note about a club's errors.
void cFEBoxScore::ShowErrors(int side)
{
    unsigned short line[200];
    unsigned short name[200];
    cFEGridGroup* names = mNames;
    cInGameTeam* team = mGame->GetTeam(side);
    int& row = mRow;
    int players = 0;
    USTR_strcpy(line, lbl_8061977C->GetText(0xC84));
    AppendText(line, ":");
    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
    row++;
    USTR_strcpy(line, lbl_8061977C->GetText(0x1998));
    AppendText(line, ": ");
    int count = team->mRosterCount;
    for (int i = 0; i < count; i++) {
        unsigned char index = i;
        int value = team->GetFieldingStat(FIELDING_ERRORS, index, STATS_THIS_GAME);
        if (value > 0) {
            players++;
            if (players > 1)
                AppendText(line, ", ");
            FormatPlayerName(name, mGame, side, team->mPlayers.mEntries[index].mPlayerID, FENAME_INITIAL);
            int season;
            if (mIsAllStarGame || mIsSingleGame)
                season = value;
            else
                season = team->GetSeasonFieldingStat(FIELDING_ERRORS, index);
            char numbers[20];
            char thisGame[20] = " ";
            char thisSeason[20] = "";
            if (value > 1)
                sprintf(thisGame, " %d", value);
            if (season > 1 && !mIsAllStarGame && !mIsSingleGame)
                sprintf(thisSeason, " (%d)", season);
            sprintf(numbers, "%s%s", thisGame, thisSeason);
            AppendText(name, numbers);
            if (USTR_strlen(line) + USTR_strlen(name) > MAX_NOTE_LENGTH) {
                names->SetCellText(row, 0, line, FEELEMENT_TEXT);
                USTR_strcpy(line, name);
                row++;
            } else {
                AppendText(line, name);
            }
        }
    }
    if (players > 0) {
        names->SetCellText(row, 0, line, FEELEMENT_TEXT);
        row++;
    }
}

// Writes the note about the wild pitches of a club's pitchers.
void cFEBoxScore::ShowWildPitches(int side)
{
    unsigned short line[200];
    unsigned short name[200];
    cFEGridGroup* names = mNames;
    cInGameTeam* team = mGame->GetTeam(side);
    int& row = mRow;
    int players = 0;
    row++;
    USTR_strcpy(line, lbl_8061977C->GetText(0xC82));
    AppendText(line, ":");
    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
    row++;
    USTR_strcpy(line, lbl_8061977C->GetText(0x1982));
    AppendText(line, ": ");
    int count = team->mPitchersUsedCount;
    for (int i = 0; i < count; i++) {
        int player = team->mPitchersUsed[(unsigned char)i].mPlayerID;
        int index = team->FindRosterIndex(player, 1);
        int value = team->GetPitchingStat(PITCHING_WILD_PITCHES, index, STATS_THIS_GAME);
        if (value > 0) {
            players++;
            if (players > 1)
                AppendText(line, ", ");
            FormatPlayerName(name, mGame, side, player, FENAME_INITIAL);
            if (value > 1) {
                char number[16];
                sprintf(number, " %d", value);
                AppendText(name, number);
            }
            if (USTR_strlen(line) + USTR_strlen(name) > MAX_NOTE_LENGTH) {
                names->SetCellText(row, 0, line, FEELEMENT_TEXT);
                USTR_strcpy(line, name);
                row++;
            } else {
                AppendText(line, name);
            }
        }
    }
    if (players > 0) {
        names->SetCellText(row, 0, line, FEELEMENT_TEXT);
        row++;
    }
    row++;
}

// Writes the notes about a club's stolen bases and its runners who were caught.
void cFEBoxScore::ShowSteals(int side)
{
    unsigned short line[200];
    unsigned short name[200];
    cFEGridGroup* names = mNames;
    cInGameTeam* team = mGame->GetTeam(side);
    int& row = mRow;
    int isSingleGame = mIsSingleGame;
    int isAllStarGame = mIsAllStarGame;
    USTR_strcpy(line, lbl_8061977C->GetText(0x3757));
    AppendText(line, ":");
    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
    row++;
    cBoxScoreNote notes[2] = { { BATTING_STEALS, 0x196C }, { BATTING_CAUGHT_STEALING, 0x1993 } };
    int count = team->mRosterCount;
    for (int note = 0; note < 2; note++) {
        int players = 0;
        USTR_strcpy(line, lbl_8061977C->GetText(notes[note].mTextId));
        AppendText(line, ": ");
        for (int i = 0; i < count; i++) {
            int stat = notes[note].mStat;
            unsigned char index = i;
            int value = team->GetBattingStat(stat, index, STATS_THIS_GAME);
            if (value > 0) {
                players++;
                if (players > 1)
                    AppendText(line, ", ");
                FormatPlayerName(name, mGame, side, team->mPlayers.mEntries[index].mPlayerID, FENAME_INITIAL);
                int season;
                if (isSingleGame || isAllStarGame)
                    season = value;
                else if (cFESettings::Get()->IsFranchise())
                    season = team->GetSeasonBattingStat(stat, index);
                else
                    season = team->GetBattingStat(stat, index, STATS_SEASON);
                char thisGame[20] = " ";
                char thisSeason[20] = "";
                char numbers[20];
                if (value > 1)
                    sprintf(thisGame, " %d", value);
                if (!isSingleGame && !isAllStarGame && season > 0)
                    sprintf(thisSeason, " (%d)", season);
                sprintf(numbers, "%s%s", thisGame, thisSeason);
                AppendText(name, numbers);
                if (USTR_strlen(line) + USTR_strlen(name) > MAX_NOTE_LENGTH) {
                    names->SetCellText(row, 0, line, FEELEMENT_TEXT);
                    USTR_strcpy(line, name);
                    row++;
                } else {
                    AppendText(line, name);
                }
            }
        }
        if (players > 0) {
            names->SetCellText(row, 0, line, FEELEMENT_TEXT);
            row++;
        }
    }
    row += 2;
}

// Writes a line for every pitcher of a club, in the order they came in. Behind the name stands who won,
// lost or saved the game, with his record in the season.
void cFEBoxScore::ShowPitchers(int side)
{
    char title[200];
    cFEGridGroup* names = mNames;
    cFEGridGroup* cells = mCells;
    cInGameTeam* team = mGame->GetTeam(side);
    int isSingleGame = mIsSingleGame;
    int isAllStarGame = mIsAllStarGame;
    int isTournament = mIsTournament;
    int round = mRound;
    int& row = mRow;

    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;
    team->GetName(title);
    names->SetCellText(row, 0, title, FEELEMENT_TEXT);
    cells->SetCellText(row, BOXSCORE_COLUMN_TITLE, lbl_8061977C->GetText(0x3754), FEELEMENT_TEXT);
    if (!isSingleGame) {
        if (isTournament)
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x39EB), FEELEMENT_TEXT);
        else if (round > -1)
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x3A69), FEELEMENT_TEXT);
        else
            cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x3755), FEELEMENT_TEXT);
    }
    row++;
    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;
    names->SetCellText(row, 0, lbl_8061977C->GetText(0xCF9), FEELEMENT_TEXT);
    cells->SetCellText(row, 1, lbl_8061977C->GetText(0x197D), FEELEMENT_TEXT);
    cells->SetCellText(row, 2, lbl_8061977C->GetText(0x1984), FEELEMENT_TEXT);
    cells->SetCellText(row, 3, lbl_8061977C->GetText(0x1996), FEELEMENT_TEXT);
    cells->SetCellText(row, 4, lbl_8061977C->GetText(0x19A3), FEELEMENT_TEXT);
    cells->SetCellText(row, 5, lbl_8061977C->GetText(0x197A), FEELEMENT_TEXT);
    cells->SetCellText(row, 6, lbl_8061977C->GetText(0x200C), FEELEMENT_TEXT);
    cells->SetCellText(row, 7, lbl_8061977C->GetText(0x1849), FEELEMENT_TEXT);
    cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, lbl_8061977C->GetText(0x196D), FEELEMENT_TEXT);
    row++;
    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row++;

    cPitchingColumn columns[7] = {
        { PITCHING_INNINGS, 1, PITCHINGCOLUMN_STAT },
        { PITCHING_HITS, 2, PITCHINGCOLUMN_SPLIT_AVERAGE },
        { PITCHING_RUNS, 3, PITCHINGCOLUMN_STAT },
        { PITCHING_EARNED_RUNS, 4, PITCHINGCOLUMN_STAT },
        { PITCHING_WALKS, 5, PITCHINGCOLUMN_SPLIT_STAT },
        { PITCHING_STRIKEOUTS, 6, PITCHINGCOLUMN_SPLIT_STAT },
        { PITCHING_HOME_RUNS, 7, PITCHINGCOLUMN_SPLIT_STAT },
    };
    int count = team->mPitchersUsedCount;
    for (int i = 0; i < count; i++) {
        unsigned short name[32];
        char text[50];
        char line[50];
        int player = team->mPitchersUsed[(unsigned char)i].mPlayerID;
        int index = team->FindRosterIndex(player, 1);
        FormatPlayerName(name, mGame, side, player, FENAME_INITIAL);
        USTR_strcpyW(text, name);
        int won = team->GetPitchingStat(PITCHING_WINS, index, STATS_THIS_GAME);
        int lost = team->GetPitchingStat(PITCHING_LOSSES, index, STATS_THIS_GAME);
        int saved = team->GetPitchingStat(PITCHING_SAVES, index, STATS_THIS_GAME);
        int wins;
        int losses;
        int saves;
        if (!mIsRecorded || cFESettings::Get()->IsFranchise()) {
            wins = team->GetSeasonPitchingStat(PITCHING_WINS, index);
            losses = team->GetSeasonPitchingStat(PITCHING_LOSSES, index);
            saves = team->GetSeasonPitchingStat(PITCHING_SAVES, index);
        } else {
            wins = team->GetPitchingStat(PITCHING_WINS, index, STATS_SEASON);
            losses = team->GetPitchingStat(PITCHING_LOSSES, index, STATS_SEASON);
            saves = team->GetPitchingStat(PITCHING_SAVES, index, STATS_SEASON);
        }
        char decision = ' ';
        char record[20] = "";
        if (won > 0)
            decision = 'W';
        else if (lost > 0)
            decision = 'L';
        else if (saved > 0)
            decision = 'S';
        if (decision == 'W' || decision == 'L') {
            if ((wins > 0 || losses > 0) && !isSingleGame && !isAllStarGame)
                sprintf(record, ", %d-%d", wins, losses);
        } else if (decision == 'S') {
            if (saves > 0 && !isSingleGame && !isAllStarGame)
                sprintf(record, ", %d", saves);
        }
        if (decision != ' ')
            sprintf(line, "%s (%c%s)", text, decision, record);
        else
            sprintf(line, "%s", text);
        USTR_frombytes(name, (const unsigned char*)line);
        names->SetCellText(row, 0, name, FEELEMENT_TEXT);

        float average;
        for (int column = 0; column < 7; column++) {
            switch (columns[column].mKind) {
            case PITCHINGCOLUMN_STAT: {
                int stat = columns[column].mStat;
                int value = team->GetPitchingStat(stat, index, STATS_THIS_GAME);
                if (stat == PITCHING_INNINGS) {
                    int outs = team->GetPitchingStat(PITCHING_OUTS, index, STATS_THIS_GAME);
                    average = (float)value + (float)outs * 0.1f;
                    sprintf(text, "%1.1f", average);
                } else {
                    sprintf(text, "%d", value);
                }
                break;
            }
            case PITCHINGCOLUMN_AVERAGE:
                average = team->GetPitchingAverage(columns[column].mStat, index, STATS_THIS_GAME);
                sprintf(text, "%.3f", average);
                break;
            case PITCHINGCOLUMN_SPLIT_STAT: {
                int value = team->GetPitchingSplitStat(columns[column].mStat, index, ALL_STAT_SPLITS,
                                                       STATS_THIS_GAME);
                sprintf(text, "%d", value);
                break;
            }
            case PITCHINGCOLUMN_SPLIT_AVERAGE:
                average = team->GetPitchingSplitAverage(columns[column].mStat, index, ALL_STAT_SPLITS,
                                                        STATS_THIS_GAME);
                sprintf(text, "%.0f", average);
                break;
            }
            cells->SetCellText(row, columns[column].mColumn, text, FEELEMENT_TEXT);
        }
        average = 0.0f;
        if (isSingleGame || isAllStarGame)
            average = team->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, index, STATS_THIS_GAME);
        else if (!mIsRecorded || cFESettings::Get()->IsFranchise())
            average = team->GetSeasonPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, index);
        else
            average = team->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, index, STATS_SEASON);
        FormatEarnedRunAverage(text, average);
        cells->SetCellText(row, BOXSCORE_COLUMN_AVERAGE, text, FEELEMENT_TEXT);
        row++;
    }
    names->SetCellText(row, 0, mDashes, FEELEMENT_TEXT);
    row += 2;
}

// Writes a note about one more of a club's batting statistics: who had it and how often.
void cFEBoxScore::ShowBattingNote(int side, int textId, int stat)
{
    unsigned short line[200];
    unsigned short name[200];
    char number[20];
    cFEGridGroup* names = mNames;
    cInGameTeam* team = mGame->GetTeam(side);
    int count = team->mRosterCount;
    int& row = mRow;
    int players = 0;
    USTR_strcpy(line, lbl_8061977C->GetText(textId));
    AppendText(line, ": ");
    for (int i = 0; i < count; i++) {
        unsigned char index = i;
        int value = team->GetBattingSplitStat(stat, index, ALL_STAT_SPLITS, STATS_THIS_GAME);
        if (value > 0) {
            players++;
            if (players > 1)
                AppendText(line, ", ");
            FormatPlayerName(name, mGame, side, team->mPlayers.mEntries[index].mPlayerID, FENAME_INITIAL);
            strcpy(number, "");
            if (value > 1)
                sprintf(number, " %d", value);
            AppendText(name, number);
            if (USTR_strlen(line) + USTR_strlen(name) > MAX_NOTE_LENGTH) {
                names->SetCellText(row, 0, line, FEELEMENT_TEXT);
                USTR_strcpy(line, name);
                row++;
            } else {
                AppendText(line, name);
            }
        }
    }
    if (players > 0) {
        names->SetCellText(row, 0, line, FEELEMENT_TEXT);
        row++;
    }
}

// Writes everything: first what the clubs did at bat and in the field, then their pitchers, and at the
// end who was walked on purpose or hit by a pitch.
void cFEBoxScore::Show()
{
    int i;
    Clear();
    for (i = 0; i < mSideCount; i++) {
        int side = mSides[i];
        ShowBatters(side);
        ShowExtraBaseHits(side);
        ShowErrors(side);
        ShowWildPitches(side);
        ShowSteals(side);
    }
    for (i = 0; i < mSideCount; i++)
        ShowPitchers(mSides[i]);
    cBoxScoreNote notes[2] = { { BATTING_INTENTIONAL_WALKS, 0x1980 }, { BATTING_HIT_BY_PITCH, 0x19A1 } };
    for (int note = 0; note < 2; note++) {
        int stat = notes[note].mStat;
        for (i = 0; i < mSideCount; i++)
            ShowBattingNote(mSides[i], notes[note].mTextId, stat);
    }
    Finish();
}

// feplayerdata.cpp: what the menus show about a player or a game. See feplayerdata.h.
#include "common/frontend/feplayerdata.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <stdio.h>
#include <string.h>

// Whether StartSeason has started a season that is not cleared yet.
static int sSeasonStarted;

// Shows the score by innings of the game that is on: a line for each club, with its runs, hits and
// errors at the end. After the ninth inning the last nine are shown. The half inning being played
// stays empty until it is over, unless userAtBat or userInField is set. A home team that wins
// without batting gets an "X".
void ShowLineScore(cBackend* game, int over, cFEGridGroup* grid, int userAtBat, int userInField)
{
    struct cLine {
        cInGameTeam* mTeam;
        int mRow;
        int mRuns;
    } lines[NUM_TEAM_SIDES];
    char text[100];

    lines[TEAM_HOME].mTeam = game->mGame.GetState()->GetTeam(TEAM_HOME);
    lines[TEAM_HOME].mRow = 2;
    lines[TEAM_HOME].mRuns = lines[TEAM_HOME].mTeam->GetRuns();
    lines[TEAM_AWAY].mTeam = game->mGame.GetState()->GetTeam(TEAM_AWAY);
    lines[TEAM_AWAY].mRow = 1;
    lines[TEAM_AWAY].mRuns = lines[TEAM_AWAY].mTeam->GetRuns();
    bool homeLeads = lines[TEAM_HOME].mRuns > lines[TEAM_AWAY].mRuns;
    bool finished = over || game->IsGameOver();
    bool showCurrent = userAtBat || userInField;

    int i;
    for (i = 0; i < NUM_TEAM_SIDES; i++) {
        lines[i].mTeam->GetAbbreviation(text);
        grid->GetCell(lines[i].mRow, 0)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    }

    int inning = game->mGame.GetState()->GetInning();
    int first = 0;
    if (inning + 1 > 9)
        first = inning - 8;
    grid->GetCell(0, 10)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(0x1996);
    grid->GetCell(0, 11)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(0x1997);
    grid->GetCell(0, 12)->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(0x1998);
    for (i = 0; i < 9; i++) {
        sprintf(text, "%d", first + i + 1);
        grid->GetCell(0, i + 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    }

    for (i = 0; i < NUM_TEAM_SIDES; i++) {
        sprintf(text, "%d", lines[i].mTeam->GetRuns());
        grid->GetCell(lines[i].mRow, 10)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);

        int hits = 0;
        cInGameTeam* team = lines[i].mTeam;
        for (unsigned char player = 0; player < team->mRosterCount; player++)
            hits += (int)team->GetBattingSplitAverage(BATTING_HITS, player, ALL_STAT_SPLITS,
                                                      STATS_THIS_GAME);
        sprintf(text, "%d", hits);
        grid->GetCell(lines[i].mRow, 11)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);

        int errors = 0;
        team = lines[i].mTeam;
        for (unsigned char player = 0; player < team->mRosterCount; player++)
            errors += team->GetFieldingStat(FIELDING_ERRORS, player, STATS_THIS_GAME);
        sprintf(text, "%d", errors);
        grid->GetCell(lines[i].mRow, 12)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    }

    for (i = 0; i < 9; i++) {
        int column = i + 1;
        for (int line = 0; line < NUM_TEAM_SIDES; line++)
            grid->GetCell(lines[line].mRow, column)
                ->GetType(FEELEMENT_TEXT, true)
                ->AsText()
                ->SetText(" ");
    }

    for (i = 0; i < first; i++) {
    }

    for (i = 0; i < 9; i++) {
        int shown = first + i;
        int homeRuns = lines[TEAM_HOME].mTeam->GetInningRuns(shown);
        int awayRuns = lines[TEAM_AWAY].mTeam->GetInningRuns(shown);
        bool current = shown == inning;
        int column = i + 1;
        if (shown > inning)
            return;
        char homeText[16];
        char awayText[16];
        strcpy(homeText, " ");
        strcpy(awayText, " ");
        if (!current || (game->mGame.GetState()->mState.mBattingSide == TEAM_HOME && showCurrent)
            || finished == true)
            sprintf(homeText, "%d", homeRuns);
        if (!current || game->mGame.GetState()->mState.mBattingSide == TEAM_HOME
            || showCurrent == true || finished == true)
            sprintf(awayText, "%d", awayRuns);
        if (current && finished && homeLeads && homeRuns == 0)
            strcpy(homeText, "X");
        grid->GetCell(lines[TEAM_HOME].mRow, column)
            ->GetType(FEELEMENT_TEXT, true)
            ->AsText()
            ->SetText(homeText);
        grid->GetCell(lines[TEAM_AWAY].mRow, column)
            ->GetType(FEELEMENT_TEXT, true)
            ->AsText()
            ->SetText(awayText);
    }
}

// Shows a list of games that are over, a row for each: the clubs, the numbers of the last nine
// innings, then each club's runs by inning and its runs, hits and errors, and at the end their
// logos if the style asks for them.
void ShowResults(cFEGridGroup* grid, const unsigned int* games, int count, int array, int style)
{
    const char* texts[36];
    char buffers[36][4];
    const unsigned short* totals[3];
    int innings[64];
    int homeInnings[64];

    grid->SetRowCount(count, false);
    grid->Init();
    int row;
    for (row = 0; row < count; row++) {
        innings[row] = lbl_8061930C->GetPairedRowHeaderCode(games[row], array) + 1;
        homeInnings[row] = GetHomeInnings(games[row], array);
    }

    for (row = 0; row < count; row++) {
        int shown = innings[row] > 9 ? 9 : innings[row];
        unsigned int awayTeam = lbl_8061930C->GetPairedRowTag(games[row], TEAM_AWAY, array);
        unsigned int homeTeam = lbl_8061930C->GetPairedRowTag(games[row], TEAM_HOME, array);

        lbl_8061930C->ReadLookupTextByKey(2, awayTeam, buffers[0]);
        texts[0] = buffers[0];
        int text = 1;
        lbl_8061930C->ReadLookupTextByKey(2, homeTeam, buffers[text]);
        texts[text] = buffers[text];
        text++;
        int inning;
        int first = innings[row] > 9 ? innings[row] - 9 : 0;
        for (inning = first; inning < innings[row]; inning++) {
            sprintf(buffers[text], "%d", inning + 1);
            texts[text] = buffers[text];
            text++;
        }
        for (inning = shown; inning < 9; inning++) {
            sprintf(buffers[text], "%d", inning + 1);
            texts[text] = buffers[text];
            text++;
        }
        grid->SetRowTexts(row, texts, FEELEMENT_TEXT, 0, text - 1);

        totals[0] = lbl_8061977C->GetText(0x1996);
        totals[1] = lbl_8061977C->GetText(0x1997);
        totals[2] = lbl_8061977C->GetText(0x1998);
        grid->SetRowTexts(row, totals, FEELEMENT_TEXT, text, text + 2);

        int next = text + 3;
        text = 0;
        for (inning = 0; inning < shown; inning++) {
            sprintf(buffers[text], "%d",
                    fn_8007FC40(lbl_8061930C, games[row], TEAM_AWAY, inning, array));
            texts[text] = buffers[text];
            text++;
        }
        for (inning = shown; inning < 9; inning++) {
            sprintf(buffers[text], "%s", "-");
            texts[text] = buffers[text];
            text++;
        }
        sprintf(buffers[text], "%d", fn_8007FD2C(lbl_8061930C, games[row], TEAM_AWAY, array));
        texts[text] = buffers[text];
        text++;
        sprintf(buffers[text], "%d", fn_8007FD54(lbl_8061930C, games[row], TEAM_AWAY, array));
        texts[text] = buffers[text];
        text++;
        sprintf(buffers[text], "%d", fn_8007FD7C(lbl_8061930C, games[row], TEAM_AWAY, array));
        texts[text] = buffers[text];
        text++;

        for (inning = 0; inning < (homeInnings[row] > 9 ? 9 : homeInnings[row]); inning++) {
            sprintf(buffers[text], "%d",
                    fn_8007FC40(lbl_8061930C, games[row], TEAM_HOME, inning, array));
            texts[text] = buffers[text];
            text++;
        }
        if (homeInnings[row] < innings[row]) {
            sprintf(buffers[text], "%s", "X");
            texts[text] = buffers[text];
            text++;
        }
        for (inning = shown; inning < 9; inning++) {
            sprintf(buffers[text], "%s", "-");
            texts[text] = buffers[text];
            text++;
        }
        sprintf(buffers[text], "%d", fn_8007FD2C(lbl_8061930C, games[row], TEAM_HOME, array));
        texts[text] = buffers[text];
        text++;
        sprintf(buffers[text], "%d", fn_8007FD54(lbl_8061930C, games[row], TEAM_HOME, array));
        texts[text] = buffers[text];
        text++;
        sprintf(buffers[text], "%d", fn_8007FD7C(lbl_8061930C, games[row], TEAM_HOME, array));
        texts[text] = buffers[text];
        text++;
        grid->SetRowTexts(row, texts, FEELEMENT_TEXT, next, next + text - 1);

        switch (style) {
        case FERESULT_NAMES:
            break;
        case FERESULT_LOGOS: {
            int logo = cFESettings::FindTeam(awayTeam);
            int league = GetTeamLeague(logo);
            grid->GetCell(row, next + text)
                ->AsGroup()
                ->Get("LOGOS", true)
                ->AsShapeList()
                ->SetLeague(league, false);
            switch (league) {
            case kTeamLevelMajor:
                break;
            case kTeamLevelAAA:
                logo -= 32;
                break;
            case kTeamLevelAA:
                logo -= 62;
                break;
            case kTeamLevelA:
                logo -= 92;
                break;
            }
            sprintf(buffers[0], "%d", logo);
            texts[0] = buffers[0];
            logo = cFESettings::FindTeam(homeTeam);
            league = GetTeamLeague(logo);
            grid->GetCell(row, next + text + 1)
                ->AsGroup()
                ->Get("LOGOS", true)
                ->AsShapeList()
                ->SetLeague(league, false);
            switch (league) {
            case kTeamLevelMajor:
                break;
            case kTeamLevelAAA:
                logo -= 32;
                break;
            case kTeamLevelAA:
                logo -= 62;
                break;
            case kTeamLevelA:
                logo -= 92;
                break;
            }
            sprintf(buffers[1], "%d", logo);
            texts[1] = buffers[1];
            grid->SetRowTexts(row, texts, FEELEMENT_SHAPE_LIST, next + text,
                              next + text + 1);
            break;
        }
        }
    }
    grid->SetHighlighted(true);
}

// How many innings the home team batted in a game that is over. It does not bat in the last one
// when it leads without it.
int GetHomeInnings(unsigned int game, int array)
{
    int full = lbl_8061930C->GetPairedRowHeaderCode(game, array);
    int innings = full + 1;
    if (!full)
        return 1;
    int last = innings > 9 ? 9 : innings;
    int runs = fn_8007FD2C(lbl_8061930C, game, TEAM_HOME, array)
               - fn_8007FC40(lbl_8061930C, game, TEAM_HOME, last - 1, array);
    if (runs > fn_8007FD2C(lbl_8061930C, game, TEAM_AWAY, array))
        return full;
    return innings;
}

// Starts the season of 162 games that manager mode is played in.
void StartSeason()
{
    if (sSeasonStarted) {
        ClearSeason();
    } else {
        cFESettings::Get()->mData.mUnk550 = 0;
        cFESettings::Get()->mData.mUnk554 = 0;
    }
    fn_800A1C54(cSeason::Get(), 2, 2, 0, 0, 162);
    sSeasonStarted = 1;
}

// Makes two games between two clubs the only ones of the season, with the user's as the only
// manager.
void SetUpGame(unsigned int homeTeam, unsigned int awayTeam, int homeController, int awayController)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
    cSeason* season = cSeason::Get();
    unsigned int userTeam = homeController != -1 ? homeTeam : awayTeam;
    unsigned short name[12];
    USTR_frombytes(name, (const unsigned char*)"MANAGER");
    int manager = database->AppendLabelRow(name);
    database->SetLabelRowWord(manager, fn_80075948(database, userTeam));
    cFESettings::Get()->mData.SetUnk600(0);
    cFESettings::Get()->mData.mUnk608 = 0;
    int day = season->GetCurrentDay();
    database->ClearPairedRows(0);
    database->AppendPairedRow(0, homeTeam, awayTeam, day, 0, 0);
    database->AppendPairedRow(0, homeTeam, awayTeam, day, 0, 0);
    bool allStar = fn_80075808(awayTeam) == 1 && fn_80075808(homeTeam) == 1;
    fn_800A3490(season, 0, 0, !allStar);
    settings->SetController(TEAM_HOME, homeController);
    settings->SetController(TEAM_AWAY, awayController);
}

// Empties the season that StartSeason started.
void ClearSeason()
{
    if (sSeasonStarted) {
        cDatabaseTableManager* database = lbl_8061930C;
        database->ClearLabelRows();
        database->ClearPairedRows(0);
        fn_800766B8(database, 0);
        sSeasonStarted = 0;
    }
}

// A batting statistic of a player.
int GetPlayerBattingStat(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                         int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetBattingStat(stat, row, set);
    }
    return fn_80073710(lbl_8061930C, stat, player, level);
}

// A pitching statistic of a player.
int GetPlayerPitchingStat(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                          int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetPitchingStat(stat, row, set);
    }
    return fn_80074754(lbl_8061930C, stat, player, level);
}

// A pitching average of a player.
float GetPlayerPitchingAverage(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                               int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetPitchingAverage(stat, row, set);
    }
    return fn_800748D4(lbl_8061930C, stat, player, level);
}

// A rating of a pitcher, with everything that changes it in the game that is on.
int GetPitcherAttribute(cInGameTeam* teams, int attribute, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        int value = team->mPlayers.mPitcherRatings.ReadInt(attribute, row);
        gAttributeOverride.ModifyPitcherAttribute(attribute, &value, side, 1);
        gAttributeBoost.ModifyPitcherAttribute(attribute, &value, side, 1);
        team->mAttributeModifier.ModifyPitcherAttribute(attribute, &value, side, 1);
        return value;
    }
    return lbl_8061930C->ReadExtendedIntByKey(attribute, player);
}

// The same from the columns that hold a fraction.
float GetPitcherAttributeFloat(cInGameTeam* teams, int attribute, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->mPlayers.mPitcherRatings.ReadFloat(attribute, row);
    }
    return lbl_8061930C->ReadExtendedFloatByKey(attribute, player);
}

// A rating or a detail of a player, with everything that changes it in the game that is on.
int GetPlayerAttribute(cInGameTeam* teams, int attribute, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        int value = team->mPlayers.mPlayerRatings.ReadInt(attribute, row);
        gAttributeOverride.ModifyPlayerAttribute(attribute, &value, side, 1);
        gAttributeBoost.ModifyPlayerAttribute(attribute, &value, side, 1);
        team->mAttributeModifier.ModifyPlayerAttribute(attribute, &value, side, 1);
        return value;
    }
    if (attribute == PLAYER_FRESHNESS)
        return fn_8007A984(lbl_8061930C, player);
    int value = lbl_8061930C->ReadAuxiliaryIntByKey(attribute, player);
    return fn_8007AD34(lbl_8061930C, attribute, player, value);
}

// The same from the columns that hold a fraction.
float GetPlayerAttributeFloat(cInGameTeam* teams, int attribute, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->mPlayers.mPlayerRatings.ReadFloat(attribute, row);
    }
    return lbl_8061930C->ReadAuxiliaryFloatByKey(attribute, player);
}

// The same from the columns that hold a text.
char* GetPlayerAttributeText(cInGameTeam* teams, int attribute, int side, unsigned int player,
                             char* text)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->mPlayers.mPlayerRatings.ReadText(attribute, row, text);
    }
    return lbl_8061930C->ReadAuxiliaryTextByKey(attribute, player, text);
}

// A pitching statistic of a player against one kind of batter.
int GetPlayerPitchingSplitStat(cInGameTeam* teams, int stat, int side, unsigned int player,
                               int split, int set, int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetPitchingSplitStat(stat, row, split, set);
    }
    return fn_80075094(lbl_8061930C, stat, player, level, split);
}

// A batting statistic of a player against one kind of pitcher.
int GetPlayerBattingSplitStat(cInGameTeam* teams, int stat, int side, unsigned int player,
                              int split, int set, int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetBattingSplitStat(stat, row, split, set);
    }
    return fn_800739E0(lbl_8061930C, stat, player, level, split);
}

// A batting average of a player against one kind of pitcher.
float GetPlayerBattingSplitAverage(cInGameTeam* teams, int stat, int side, unsigned int player,
                                   int split, int set, int level)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetBattingSplitAverage(stat, row, split, set);
    }
    return fn_80073C10(lbl_8061930C, stat, player, level, split);
}

// A rating of a batter against the left-handed (split 0) or the right-handed (split 1) pitchers,
// with everything that changes it in the game that is on.
int GetPlayerHandRating(cInGameTeam* teams, int rating, int side, unsigned int player, int split)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        int value = team->GetHandRating(rating, row, split);
        gAttributeOverride.ModifyBatterAttribute(rating, &value, side, 1);
        gAttributeBoost.ModifyBatterAttribute(rating, &value, side, 1);
        team->mAttributeModifier.ModifyBatterAttribute(rating, &value, side, 1);
        return value;
    }
    int value = lbl_8061930C->ReadAuxiliarySecondaryIntByKey(rating, player, split);
    return fn_8007ADD0(lbl_8061930C, rating, player, value);
}

// A pitching statistic of a player's career.
int GetPlayerCareerPitchingStat(cInGameTeam* teams, int stat, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetCareerPitchingStat(stat, row);
    }
    return lbl_8061930C->ReadExtendedTailIntByKey(stat, player);
}

// A pitching average of a player's career.
float GetPlayerCareerPitchingAverage(cInGameTeam* teams, int stat, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetCareerPitchingAverage(stat, row);
    }
    return lbl_8061930C->ReadExtendedTailFloatByKey(stat, player);
}

// A batting statistic of a player's career.
int GetPlayerCareerBattingStat(cInGameTeam* teams, int stat, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetCareerBattingStat(stat, row);
    }
    return lbl_8061930C->ReadAuxiliaryTailIntByKey(stat, player);
}

// A batting average of a player's career.
float GetPlayerCareerBattingAverage(cInGameTeam* teams, int stat, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int row = team->FindRosterIndex(player, 1);
        return team->GetCareerBattingAverage(stat, row);
    }
    return lbl_8061930C->ReadAuxiliaryTailFloatByKey(stat, player);
}

// Whether a player is a pitcher.
int IsPitcher(cInGameTeam* teams, int side, unsigned int player)
{
    if (teams) {
        cInGameTeam* team = &teams[side];
        int position = team->GetPrimaryPosition(team->FindRosterIndex(player, 1));
        return position == POSITION_PITCHER || position == POSITION_RELIEVER;
    }
    return fn_8007A270(lbl_8061930C, player);
}

// Gives how good a player is overall, before GetOverallRating turns it into a rating. With teams
// it counts his ratings in the game that is on.
float GetPlayerOverallValue(cInGameTeam* teams, unsigned int player)
{
    cBackend* game = 0;
    if (teams)
        game = lbl_806192E0->mGames[0];
    return fn_8007824C(player, game);
}

// A detail of somebody in one of the database's tables of people.
int GetPersonAttribute(cInGameTeam* teams, int attribute, int side, int table, unsigned int key)
{
    int value = 0;
    switch (table) {
    case FEPERSON_MANAGER: {
        int columns[] = { 1, 6, 11, 12, 13 };
        int column = columns[attribute];
        if (teams)
            value = teams[side].mManager.ReadInt(column, 0);
        else
            value = lbl_8061930C->ReadTable0IntByKey(column, key);
        break;
    }
    case FEPERSON_TABLE_1: {
        int columns[] = { 17, 4, 5, 6, 7 };
        int column = columns[attribute];
        if (!teams)
            value = lbl_8061930C->ReadTable1IntByKey(column, key);
        break;
    }
    case FEPERSON_TABLE_2: {
        int columns[] = { 18, 5, 6, 7, 8 };
        int column = columns[attribute];
        if (!teams)
            value = lbl_8061930C->ReadTable2IntByKey(column, key);
        break;
    }
    case FEPERSON_TABLE_3: {
        int columns[] = { 15, 8, 15, 15, 15 };
        int column = columns[attribute];
        if (!teams)
            value = lbl_8061930C->ReadTable3IntByKey(column, key);
        break;
    }
    case FEPERSON_TABLE_4: {
        int columns[] = { 14, 4, 14, 14, 14 };
        int column = columns[attribute];
        if (!teams)
            value = lbl_8061930C->ReadTable4IntByKey(column, key);
        break;
    }
    }
    return value;
}

// Finds the clubs of the game that is on, or that a game's menus are about, and the side a player
// is on.
void FindPlayerTeam(cInGameTeam** teams, int* side, unsigned int player)
{
    if (cFEManager::Get()->IsInGame()) {
        cTPScene* scene = GetSceneAt(0);
        *teams = scene->mBackend->mGame.GetState()->mTeams;
        *side = scene->FindPlayer(player)->mInt708;
    } else if (cFESettings::Get()->mData.mUnk648 == 1) {
        *teams = lbl_806192E0->mGames[0]->mGame.GetState()->mTeams;
        *side = (*teams)[TEAM_AWAY].FindRosterIndex(player, 0) == NO_ROSTER_INDEX
                    ? TEAM_HOME
                    : TEAM_AWAY;
    } else {
        *teams = 0;
        *side = NO_TEAM_SIDE;
    }
}

#include "common/frontend/screens/febatpitchinfo.h"

#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The parts are found in Init.
cFEBatPitchInfo::cFEBatPitchInfo(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mName = 0;
    mFace = 0;
    mLogo = 0;
    mPitcherInfo = 0;
    mPitcherStats = 0;
    mBatterInfo = 0;
    mBatterStats = 0;
    mZonesLeft = 0;
    mZonesRight = 0;
    mBatter = 0;
    mPitcher = 0;
}

// Finds the parts of the layout.
void cFEBatPitchInfo::Init() {
    cFEMenuScreen::Init();
    mBatter = Get("BATTER", true)->AsGroup();
    mPitcher = Get("PITCHER", true)->AsGroup();
    mName = GetPath("COMMON/NAME")->AsText();
    mFace = GetPath("COMMON/FACE")->AsShape();
    mLogo = GetPath("COMMON/TEAMLOGO")->AsShapeList();
    mPitcherInfo = mPitcher->Get("PITCHERINFOGRID", true)->AsGridGroup();
    mPitcherStats = mPitcher->Get("STATS", true)->AsGridGroup();
    mBatterInfo = mBatter->Get("BATTERINFOGRID", true)->AsGridGroup();
    mBatterStats = mBatter->Get("STATS", true)->AsGridGroup();
    mZonesLeft = mBatterInfo->Get("VSLHP", true)->AsGroup();
    mZonesRight = mBatterInfo->Get("VSRHP", true)->AsGroup();
    mFace->SetVisible(false);
}

// Shows a player with the numbers of one year.
void cFEBatPitchInfo::Show(unsigned int player, int showFullName, int set, int isMajors,
                           int asBatter) {
    Show(player, showFullName, set, 0, isMajors, asBatter);
}

// Shows a player. A set other than this year's stands for the whole career, and so does a player
// without a club.
void cFEBatPitchInfo::Show(unsigned int player, int showFullName, int set, int isCareer,
                           int isMajors, int asBatter) {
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
    if (team != 0) {
        int level = database->GetTeamLevel(team);
        if (level == kTeamLevelCount)
            level = kTeamLevelMajor;
        if (set == STATS_THIS_YEAR) {
            set = GetLevelStatSet(isMajors == 1 ? kTeamLevelMajor : level, 1);
            if (set == STATS_THIS_YEAR && cSeason::Get()->IsOffseason())
                set = STATS_LAST_YEAR;
        } else {
            isCareer = 1;
        }
    } else {
        isCareer = 1;
    }
    if (database->IsPitcher(player) && !asBatter) {
        mPitcherInfo->SetRowCount(mPitcherInfo->GetRowCount(), false);
        mPitcherInfo->Init();
        int current = lbl_8061930C->ReadExtendedIntByKey(PITCHATTRIB_CURRENT_STAMINA_NL, player);
        int stamina = lbl_8061930C->ReadExtendedIntByKey(PITCHATTRIB_STAMINA, player);
        if (cFESettings::Get()->IsFranchise())
            sprintf(text, "%d/%d", Min(current, 99), Min(stamina, 99));
        else
            sprintf(text, "%d", Min(stamina, 99));
        mPitcherInfo->SetCellText(0, 1, text, FEELEMENT_TEXT);
        ShowPitches(mPitcherInfo, player, 1);
        int wins;
        int losses;
        if (isCareer) {
            wins = database->ReadExtendedTailIntByKey(CAREER_WINS, player);
            losses = database->ReadExtendedTailIntByKey(CAREER_LOSSES, player);
        } else {
            wins = database->GetPitchingStat(PITCHING_WINS, player, set);
            losses = database->GetPitchingStat(PITCHING_LOSSES, player, set);
        }
        sprintf(text, "%d-%d", wins, losses);
        mPitcherStats->SetCellText(0, 1, text, FEELEMENT_TEXT);
        average = 0.0f;
        if (isCareer)
            average = database->ReadExtendedTailFloatByKey(CAREER_EARNED_RUN_AVERAGE, player);
        else
            average = database->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
        FormatEarnedRunAverage(text, average);
        mPitcherStats->SetCellText(1, 1, text, FEELEMENT_TEXT);
        int strikeouts;
        if (isCareer)
            strikeouts = database->ReadExtendedTailIntByKey(CAREER_PITCHER_STRIKEOUTS, player);
        else
            strikeouts =
                database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS);
        sprintf(text, "%d", strikeouts);
        mPitcherStats->SetCellText(2, 1, text, FEELEMENT_TEXT);
        mBatter->SetVisible(false);
        mPitcher->SetVisible(true);
    } else {
        mBatterInfo->SetRowCount(mBatterInfo->GetRowCount(), false);
        mBatterInfo->Init();
        int row = 0;
        ShowHotZones(player, mZonesLeft, SPLIT_LEFT, 0, 1);
        ShowHotZones(player, mZonesRight, SPLIT_RIGHT, 0, 1);
        for (int i = 0; i < NUM_STAT_SPLITS; i++) {
            int split = i == 0 ? SPLIT_LEFT : SPLIT_RIGHT;
            sprintf(text, "%d",
                    GetPlayerHandRating(0, LRATTRIB_POWER, NO_TEAM_SIDE, player, split));
            mBatterInfo->SetCellText(row, 1, text, FEELEMENT_TEXT);
            row++;
            sprintf(text, "%d",
                    GetPlayerHandRating(0, LRATTRIB_CONTACT, NO_TEAM_SIDE, player, split));
            mBatterInfo->SetCellText(row, 1, text, FEELEMENT_TEXT);
            row++;
            sprintf(text, "%d",
                    Min(GetPlayerAttribute(0, PLAYERATTRIB_SPEED, NO_TEAM_SIDE, player), 99));
            mBatterInfo->SetCellText(row, 1, text, FEELEMENT_TEXT);
            row++;
        }
        row = 0;
        average = 0.0f;
        if (isCareer)
            average = database->ReadAuxiliaryTailFloatByKey(CAREER_BATTING_AVERAGE, player);
        else
            average = database->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
        FormatAverage(text, average);
        mBatterStats->SetCellText(row, 1, DropLeadingZero(text), FEELEMENT_TEXT);
        row++;
        int value;
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_RUNS_BATTED_IN, player);
        else
            value =
                database->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, set, ALL_STAT_SPLITS);
        sprintf(text, "%d", value);
        mBatterStats->SetCellText(row, 1, text, FEELEMENT_TEXT);
        row++;
        if (isCareer)
            value = database->ReadAuxiliaryTailIntByKey(CAREER_HOME_RUNS, player);
        else
            value = database->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, ALL_STAT_SPLITS);
        sprintf(text, "%d", value);
        mBatterStats->SetCellText(row, 1, text, FEELEMENT_TEXT);
        row++;
        mBatter->SetVisible(true);
        mPitcher->SetVisible(false);
    }
    ShowHappiness(Get("HAPPINESS", true)->AsGroup(), player);
    SetVisible(true);
}

// Hides the card.
void cFEBatPitchInfo::Hide() {
    SetVisible(false);
}

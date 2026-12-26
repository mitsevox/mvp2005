#include "common/frontend/statpumpersubmenu.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/frontend/fedebugmenu.h"
#include "common/frontend/fesettings.h"
#include "gamelib/gamelib.h"
#include "gc/exception/gameloop.h"

#include <string.h>

// EA's names of the statistics (common/database/database_all.cpp).
extern const char* gBatStatColumns[];
extern const char* gSplitBatStatColumns[];
extern const char* gBatCareerColumns[];
extern const char* gFieldStatColumns[];
extern const char* gPitchCareerColumns[];
extern const char* gPitchStatColumns[];
extern const char* gSplitPitchStatColumns[];

cPlayerStatPumperSubMenu* cPlayerStatPumperSubMenu::sInstance = 0;

// The names of the kinds of statistics, and of the statistics of each kind with how many there are.
static const char* sStatKindNames[NUM_STATKINDS] = {
    "Career Batter Stat", "Season LR Batter Stat", "Season General Batter Stat", "Season Fielder Stat",
    "Career Pitcher Stat", "Season LR Pitcher Stat", "Season General Pitcher Stat"
};
static const char** sStatNames[NUM_STATKINDS] = {
    gBatCareerColumns, gSplitBatStatColumns, gBatStatColumns, gFieldStatColumns,
    gPitchCareerColumns, gSplitPitchStatColumns, gPitchStatColumns
};
static const int sStatCounts[NUM_STATKINDS] = {7, 12, 4, 3, 9, 11, 14};

// The most that a statistic can be set to.
enum { kMaxStat = 10000 };

// Fills the page. There is only one: a second one deletes itself.
cPlayerStatPumperSubMenu::cPlayerStatPumperSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mExecuteChanges("Execute Changes", ExecuteChanges),
      mPlayerItem("Player ID Index", &mPlayer, 0, 1, 0, 100),
      mUsesRightItem("LR Stats Use Right (Set to NO for Left)", &mUsesRight, true) {
    mPlayerIDs = 0;
    mPlayerCount = 0;
    mPlayer = 0;
    mLastPlayer = 0;
    mUsesRight = true;
    mLastUsesRight = true;
    AddItem(&mExecuteChanges);
    AddItem(&mPlayerItem);
    AddItem(&mUsesRightItem);
    for (int kind = 0; kind < NUM_STATKINDS; ++kind) {
        mStatItems[kind].ReplaceLabel(sStatKindNames[kind]);
        mStatItems[kind].SetNames(sStatNames[kind], sStatCounts[kind]);
        mValueItems[kind].ReplaceLabel("value");
        mValueItems[kind].SetLowest(0);
        mValueItems[kind].SetHighest(kMaxStat);
        mValueItems[kind].SetStep(1);
        mValueItems[kind].SetTarget(&mValues[kind]);
        AddItem(&mStatItems[kind]);
        AddItem(&mValueItems[kind]);
    }
    MEM_clear(mValues, sizeof(mValues));
    MEM_clear(mStats, sizeof(mStats));
    MEM_clear(&mOrganization, sizeof(mOrganization));
    MEM_clear(mName, sizeof(mName));
    mPlayerItem.SetLabel(mName);
    if (!sInstance)
        sInstance = this;
    else
        delete this;
}

// Forgets the page.
cPlayerStatPumperSubMenu::~cPlayerStatPumperSubMenu() {
    sInstance = 0;
}

// Reads this year's numbers, and those of the career, from the database. A batter has zeros for the
// pitching.
void cPlayerStatPumperSubMenu::ReadStats(int kind) {
    unsigned int player = mPlayerIDs[mPlayer];
    cDatabaseTableManager* database = gDatabase;
    if (kind == STATKIND_CAREER_BATTING || kind == STATKIND_ALL) {
        mStats[STATKIND_CAREER_BATTING] = mStatItems[STATKIND_CAREER_BATTING].GetChoice();
        mValues[STATKIND_CAREER_BATTING] =
            database->ReadAuxiliaryTailIntByKey(mStats[STATKIND_CAREER_BATTING], player);
    }
    if (kind == STATKIND_BATTING_SPLIT || kind == STATKIND_ALL) {
        mStats[STATKIND_BATTING_SPLIT] = mStatItems[STATKIND_BATTING_SPLIT].GetChoice();
        mValues[STATKIND_BATTING_SPLIT] = database->GetBattingSplitStat(
            mStats[STATKIND_BATTING_SPLIT], player, STATS_THIS_YEAR, mUsesRight ? 1 : 0);
    }
    if (kind == STATKIND_BATTING || kind == STATKIND_ALL) {
        mStats[STATKIND_BATTING] = mStatItems[STATKIND_BATTING].GetChoice();
        mValues[STATKIND_BATTING] =
            database->GetBattingStat(mStats[STATKIND_BATTING], player, STATS_THIS_YEAR);
    }
    if (kind == STATKIND_FIELDING || kind == STATKIND_ALL) {
        mStats[STATKIND_FIELDING] = mStatItems[STATKIND_FIELDING].GetChoice();
        mValues[STATKIND_FIELDING] =
            database->ReadAuxiliarySlotIntByKey(mStats[STATKIND_FIELDING], player, STATS_THIS_YEAR);
    }
    if (database->IsPitcher(player)) {
        if (kind == STATKIND_CAREER_PITCHING || kind == STATKIND_ALL) {
            mStats[STATKIND_CAREER_PITCHING] = mStatItems[STATKIND_CAREER_PITCHING].GetChoice();
            mValues[STATKIND_CAREER_PITCHING] =
                database->ReadExtendedTailIntByKey(mStats[STATKIND_CAREER_PITCHING], player);
        }
        if (kind == STATKIND_PITCHING_SPLIT || kind == STATKIND_ALL) {
            mStats[STATKIND_PITCHING_SPLIT] = mStatItems[STATKIND_PITCHING_SPLIT].GetChoice();
            mValues[STATKIND_PITCHING_SPLIT] = database->GetPitchingSplitStat(
                mStats[STATKIND_PITCHING_SPLIT], player, STATS_THIS_YEAR, mUsesRight ? 1 : 0);
        }
        if (kind == STATKIND_PITCHING || kind == STATKIND_ALL) {
            mStats[STATKIND_PITCHING] = mStatItems[STATKIND_PITCHING].GetChoice();
            mValues[STATKIND_PITCHING] =
                database->GetPitchingStat(mStats[STATKIND_PITCHING], player, STATS_THIS_YEAR);
        }
    } else {
        mStats[STATKIND_CAREER_PITCHING] = mStatItems[STATKIND_CAREER_PITCHING].GetChoice();
        mStats[STATKIND_PITCHING_SPLIT] = mStatItems[STATKIND_PITCHING_SPLIT].GetChoice();
        mStats[STATKIND_PITCHING] = mStatItems[STATKIND_PITCHING].GetChoice();
        mValues[STATKIND_CAREER_PITCHING] = 0;
        mValues[STATKIND_PITCHING_SPLIT] = 0;
        mValues[STATKIND_PITCHING] = 0;
    }
}

// Writes all the numbers on the page to the database.
void cPlayerStatPumperSubMenu::WriteStats() {
    unsigned int player = mPlayerIDs[mPlayer];
    cDatabaseTableManager* database = gDatabase;
    database->WriteAuxiliaryTailIntByKey(mStats[STATKIND_CAREER_BATTING], player,
                                         mValues[STATKIND_CAREER_BATTING]);
    database->WriteAuxiliaryGroupSubindexIntByKey(mStats[STATKIND_BATTING_SPLIT], player,
                                                  STATS_THIS_YEAR, mUsesRight ? 1 : 0,
                                                  mValues[STATKIND_BATTING_SPLIT]);
    database->WriteAuxiliaryGroupIntByKey(mStats[STATKIND_BATTING], player, STATS_THIS_YEAR,
                                          mValues[STATKIND_BATTING]);
    database->WriteAuxiliarySlotIntByKey(mStats[STATKIND_FIELDING], player, STATS_THIS_YEAR,
                                         mValues[STATKIND_FIELDING]);
    if (database->IsPitcher(player)) {
        database->WriteExtendedTailIntByKey(mStats[STATKIND_CAREER_PITCHING], player,
                                            mValues[STATKIND_CAREER_PITCHING]);
        database->WriteExtendedGroupSubindexIntByKey(mStats[STATKIND_PITCHING_SPLIT], player,
                                                     STATS_THIS_YEAR, mUsesRight ? 1 : 0,
                                                     mValues[STATKIND_PITCHING_SPLIT]);
        database->WriteExtendedGroupIntByKey(mStats[STATKIND_PITCHING], player, STATS_THIS_YEAR,
                                             mValues[STATKIND_PITCHING]);
    }
}

// The name is the label of the line that goes through the players.
void cPlayerStatPumperSubMenu::ShowName() {
    char lastName[16];
    unsigned int player = mPlayerIDs[mPlayer];
    cDatabaseTableManager* database = gDatabase;
    database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, mName);
    database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, lastName);
    strcat(mName, " ");
    strcat(mName, lastName);
    ReportDebugMessage("Now examining: %s\n", mName);
}

// What the line "Execute Changes" does.
void cPlayerStatPumperSubMenu::ExecuteChanges() {
    sInstance->WriteStats();
}

// Another player or the other hand asks for all the numbers, another statistic only for its own.
bool cPlayerStatPumperSubMenu::HasChanged(int* kind) {
    if (mPlayer != mLastPlayer || mUsesRight != mLastUsesRight) {
        mLastPlayer = mPlayer;
        mLastUsesRight = mUsesRight;
        ShowName();
        *kind = STATKIND_ALL;
        return true;
    }
    for (int i = 0; i < NUM_STATKINDS; ++i) {
        if (mStatItems[i].GetChoice() != mStats[i]) {
            *kind = i;
            return true;
        }
    }
    return false;
}

// Reads the numbers again that the button has made old.
void cPlayerStatPumperSubMenu::HandleButton(int button) {
    int kind;
    cMenuPages::HandleButton(button);
    if (HasChanged(&kind))
        ReadStats(kind);
}

// Lists the players of the user's organization and shows the first. Outside a franchise the front end's
// debug menu is opened in its place. When no player is found there is no list, but ShowName and
// ReadStats read from it all the same, at address 0.
void cPlayerStatPumperSubMenu::Enter() {
    cMenuPages::Enter();
    if (!cFESettings::Get()->IsFranchise()) {
        ReportDebugMessage("Cannot start StatPumperSubMenu in a non-franchise game!\n");
        if (gFEDebugMenu)
            gFEDebugMenu->Open();
        return;
    }
    cPickListOf<int, 250> players;
    mOrganization = gDatabase->GetLabelRowWord(0);
    ListAllRosters(&players, mOrganization);
    if (players.IsFilled() == 1) {
        players.First();
        mPlayerCount = players.GetCount();
        mPlayerItem.SetHighest(mPlayerCount - 1);
        if (!mPlayerIDs)
            mPlayerIDs = new ((cMemHeap*)0x100) unsigned int[mPlayerCount];
        for (unsigned int i = 0; i < mPlayerCount; ++i)
            mPlayerIDs[i] = players[i];
        players.Last();
    } else {
        ReportDebugMessage("cPlayerStatPumperSubMenu: Unable to do player query\n");
        strcpy(mName, "Database query failed!");
    }
    ShowName();
    ReadStats(STATKIND_ALL);
}

// Gives the list of players back.
void cPlayerStatPumperSubMenu::Leave() {
    if (mPlayerIDs) {
        delete[] mPlayerIDs;
        mPlayerIDs = 0;
        mPlayerCount = 0;
    }
}

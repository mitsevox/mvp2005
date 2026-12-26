#include "common/frontend/fedebugmenu.h"

#include "common/animation/animclientregistry.h"
#include "common/assetmanager/ballparklook.h"
#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "gc/exception/bigfilesizes.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/hlsfile.h"
#include "realcore/realmem.h"

#include <stdio.h>

// What can be asked for as the film of a celebration: none, "Don't Override", or one of the two.
enum { NUM_TRANSITION_CHOICES = 3 };
static const char* sTransitionNames[NUM_TRANSITION_CHOICES] = {"Don't Override", "TSGENERIC", "TSCELEBRATE"};

// What a report about a simulated year covers.
enum { REPORT_DAY = 1, REPORT_MONTH, REPORT_YEAR };

// The season is not told a day to stop at: it goes on until something else stops it.
enum { NO_LAST_DAY = 0x7FFFFFFF };

// The four dumps of memory are empty in the finished game.
void DumpMemory()
{
}

void DumpFrontendMemory()
{
}

void DumpBeastMemory()
{
}

void DumpAptMemory()
{
}

// Gives the user's profile the MVP Points that the line above shows.
void AddMvpPoints()
{
    int row = gDatabase->GetSelectedStoredRow();
    if (row != -1)
        gDatabase->AccumulateRowCounters(row, (int)lbl_8061B9A0->GetPoints());
}

// Does nothing: the function of the season that it calls is empty.
void RunPlayerProgression()
{
    cSeason::Get()->Unk800A3DF4();
}

// Writes the rosters to a file, packed.
void DumpRosters()
{
    unsigned int size = gDatabase->GetTransferSize(SECTION_ROSTERS);
    char* buffer = new ((cMemHeap*)0x100) char[size];
    char* packed = new ((cMemHeap*)0x100) char[size];
    DatabaseBufferWriter writer;
    gDatabase->TransferSections(buffer, size, SECTION_ROSTERS, 0, writer);
    int packedSize = RefPackEncodeOrMeasure((const unsigned char*)buffer, size, packed, 1);
    FILE_save("rost.bin", packed, packedSize);
    delete buffer;
    delete packed;
}

// Empty in the finished game: nothing is verified.
void VerifyDatabase()
{
}

// Empty in the finished game: no report is made about the day, the month or the year.
void ReportSimulation(cSeason* season, PackedCalendarDate date, int period)
{
}

// Part of a simulated year: what starts it, how long it lasts and what is done in each frame of it.
class cSimYearPart {
public:
    cSimYearPart(cSeason* season) : mSeason(season) {}
    virtual ~cSimYearPart() {}

    virtual void Begin() {}
    virtual int IsRunning() { return 0; }
    virtual void Update() {}

protected:
    // Lets the season go on for as long as it stops to ask the user something.
    void AnswerStops()
    {
        while (mSeason->GetState() == SEASON_STOPPED)
            mSeason->Resume(1);
    }
    // The same, but puts the user's rosters in order first where that is what it stopped for.
    void AnswerRosterStops()
    {
        while (mSeason->GetState() == SEASON_STOPPED) {
            if (mSeason->GetStop() == SEASON_STOP_INJURY || mSeason->GetStop() == SEASON_STOP_PLAYER_HEALED ||
                mSeason->GetStop() == SEASON_STOP_DISABLED_LIST) {
                unsigned int team;
                int problem;
                if (!mSeason->CheckUserRosters(&team, &problem))
                    FixRosters(team);
            }
            mSeason->Resume(1);
        }
    }

    cSeason* mSeason;
};

// The regular season, up to its last day.
class cSimRegularSeason : public cSimYearPart {
public:
    cSimRegularSeason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimRegularSeason() {}

    virtual void Begin() { mSeason->PlayToDay(NO_LAST_DAY); }
    virtual int IsRunning() { return !mSeason->IsRegularSeasonOver(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerRosterStops();
        mSeason->PlayToDay(NO_LAST_DAY);
    }
};

// The playoffs, up to the start of the offseason.
class cSimPlayoffs : public cSimYearPart {
public:
    cSimPlayoffs(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimPlayoffs() {}

    virtual void Begin()
    {
        mSeason->Play();
        mSeason->ClientSlot5();
    }
    virtual int IsRunning() { return !mSeason->IsOffseason(); }
    virtual void Update()
    {
        mSeason->PlayToDay(NO_LAST_DAY);
        mSeason->ClientSlot5();
        AnswerRosterStops();
        mSeason->Play();
        mSeason->ClientSlot5();
    }
};

// The offseason, which only stops when it has something to ask.
class cSimOffseason : public cSimYearPart {
public:
    cSimOffseason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimOffseason() {}

    virtual void Begin() {}
    virtual int IsRunning() { return mSeason->IsOffseason(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerStops();
    }
};

// Spring training, up to its last day.
class cSimSpringTraining : public cSimYearPart {
public:
    cSimSpringTraining(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimSpringTraining() {}

    virtual void Begin() { mSeason->CheckRosters(); }
    virtual int IsRunning() { return !mSeason->IsSpringTrainingOver(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerStops();
        mSeason->PlayToDay(NO_LAST_DAY);
    }
};

// What is left before the next regular season.
class cSimPreseason : public cSimYearPart {
public:
    cSimPreseason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimPreseason() {}

    virtual void Begin() { mSeason->CheckRosters(); }
    virtual int IsRunning() { return !mSeason->IsRegularSeason(); }
    virtual void Update()
    {
        mSeason->Play();
        mSeason->ClientSlot5();
        AnswerStops();
    }
};

// Plays a whole year without the menus, from the regular season to the next one.
void SimYear(int year)
{
    cSeason* season = cSeason::Get();
    cSimRegularSeason regularSeason(season);
    cSimPlayoffs playoffs(season);
    cSimOffseason offseason(season);
    cSimSpringTraining springTraining(season);
    cSimPreseason preseason(season);
    cSimYearPart* const parts[] = { &regularSeason, &playoffs, &offseason, &springTraining,
                                    &preseason };
    int lastDay = 0;
    PackedCalendarDate lastDate;

    for (int i = 0; i < 5; ++i) {
        parts[i]->Begin();
        while (parts[i]->IsRunning()) {
            parts[i]->Update();
            int day = season->GetDay();
            DrawAnimOwners();
            PackedCalendarDate today = GetDayDate(day);
            static char label[256];
            sprintf(label, "Sim Year (Current Date=%d/%d/%d)", today.month, today.day,
                    today.year);
            if (gSimDateLabel)
                gSimDateLabel->CopyLabel(label);
            if (gOwnerSimDateLabel)
                gOwnerSimDateLabel->CopyLabel(label);
            if (day > lastDay) {
                lastDay = day;
                PackedCalendarDate date = GetDayDate(day);
                if (season->mKind == SEASON_DYNASTY) {
                    ReportSimulation(season, date, REPORT_DAY);
                    if (date.month > lastDate.month)
                        ReportSimulation(season, date, REPORT_MONTH);
                    lastDate = date;
                }
            }
        }
        if (i == 0 && season->mKind == SEASON_DYNASTY) {
            ReportSimulation(season, lastDate, REPORT_MONTH);
            ReportSimulation(season, lastDate, REPORT_YEAR);
        }
        season->ClientSlot5();
    }
}

// Plays as many years as the line "Number of Sim Years" says, one after the other.
void SimYears()
{
    int count = gSimYearCount;
    for (int left = count; left > 0; --left)
        SimYear(count - left + 1);
}

// Writes the rosters to a file as they are. The buffer is never freed, which is EA's slip.
void DumpUncompressedRosters()
{
    unsigned int size = gDatabase->GetTransferSize(SECTION_ROSTERS);
    char* buffer = new ((cMemHeap*)0x100) char[size];
    DatabaseBufferWriter writer;
    gDatabase->TransferSections(buffer, size, SECTION_ROSTERS, 0, writer);
    FILE_save("urost.bin", buffer, size);
}

// Empty in the finished game: nothing is written.
void DumpDatabase()
{
}

// Has the layouts of the menus read from the disc again, and closes the debug menu.
void ReloadLayouts()
{
    cFEManager::Get()->GetScreenFactory()->ReloadLayouts();
    lbl_8061B998->Hide();
}

// Skips the rest of the song that plays.
void PlayNextSong()
{
    SongPlayer::Get()->PlayNext(0);
}

// Leaves the screen that is up as its Back button does.
void SimulateBack()
{
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, 0);
}

// Takes every player of every club off its roster.
void ReleaseAllPlayers()
{
    cDatabaseTableManager* database = gDatabase;
    cTeamList<130> teams;
    cPlayerList<40> players;
    ListTeams(&teams, TEAMS_ALL_LEVELS);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int team = teams[i];
        ListRosterPlayers(&players, team);
        for (unsigned int j = 0; j < players.GetCount(); ++j)
            database->RemoveTeamPlayer(team, players[j]);
    }
}

// The lines of the two pages that simulate years. Their text shows the date that has been reached.
cMenuAction* gSimDateLabel = 0;
cMenuAction* gOwnerSimDateLabel = 0;

// "Injure Players Frequently", and whether a game records the controllers.
bool gInjureOften = false;
bool gRecordsControllers = false;

// The switches and numbers of the game that the lines show and change.
extern bool gDrawFPSCounter;
extern bool gDrawDebugText;
extern bool gDrawXboxSafeZone;
extern bool gDrawFrameRateGraph;
extern bool gShowHappinessDebug;
extern int gComputerBudgetChange;
extern bool gUsesForcedStrength;  // the strength of every club is forced to the next number
extern float gForcedStrength;
extern bool lbl_8061B98C;  // nothing reads it

// Fills the page.
cFEDebugMenu::cFEDebugMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mStatPumperItem("Stat Pumper (Franchise Only)", &mStatPumper),
      mStatPumper(0),
      mReloadLayouts("Reload Layouts (Enter/Exit the screen!)", ReloadLayouts),
      mNextSong("Next Song", PlayNextSong),
      mSimulateBack("Simulate BACK", SimulateBack),
      mShowFPS("Show FPS", false),
      mScreenMemory(""),
      mOtherMemory(""),
      mTotalMemory(""),
      mFreeMemory(""),
      mBankBalance("Owner Bank Balance", 10000000.0f, 500000.0f, -20000000.0f, 200000000.0f),
      mUnkFCC(""),
      mLoadTime("Current Load Time", 13, 1, 0, 13),
      mBigFileSizes(""),
      mDumpMemory("Perform Memory Dump", DumpMemory),
      mDumpFrontendMemory("Perform FE Mem Class Dump", DumpFrontendMemory),
      mDumpBeastMemory("Perform Beast Mem Class Dump", DumpBeastMemory),
      mDumpAptMemory("Perform Apt Mem Class Dump", DumpAptMemory),
      mDumpRosters("Perform RosterDump", DumpRosters),
      mDumpUnpackedRosters("Perform UncompressedRosterDump", DumpUncompressedRosters),
      mSimLogItem("Sim Log Tuning", &mSimLog),
      mOwnerSimItem("Owner Mode Sim Tool", &mOwnerSim),
      mDumpDatabase("Perform Database Dump", DumpDatabase),
      mTransition("Play Transition Anim", sTransitionNames, NUM_TRANSITION_CHOICES, 0),
      mGoToOffseason("Shortcut To Off-Season", false),
      mHappinessItem("Happiness Tuning", &mHappiness),
      mOwnerModeItem("Owner Mode Tuning", &mOwnerMode),
      mBudgets("Budgets", false),
      mManagerRating("Manager Rating", false),
      mGameImpact("Game Impact", false),
      mFairTrades("Fair Trades", false),
      mCpuTrades("Cpu-Initiated Trades", false),
      mTradeDeadline("Trade Deadline", false),
      mTestTeam("Test Team", 0),
      mUserTeam("User Team", 0),
      mForceManagerRating("Override Manager Rating", false),
      mForcedManagerRating("Manager Rating", 0.75f, 0.05f, 0.0f, 1.0f),
      mSoakTest("Franchise Soak Test", false),
      mUseDebugInGame("Use Debug In-Game", false),
      mForceMomentum("Force Momentum", false),
      mMomentum("Force Momentum Value", 0.0f, 0.1f, -1.0f, 1.0f),
      mUnlockEverything("Unlock All Unlockables", UnlockEverythingAndUniform),
      mPoints("MVP Points", 10000.0f, 1000.0f, 0.0f, 50000.0f),
      mAddPoints("Add Points", AddMvpPoints),
      mRunProgression("Run Player Progression (Dynasty Only)", RunPlayerProgression),
      mOdmTest("ODM Stress Test (Main Menu Only)", false),
      mLogAudio("Enable Audio EVLOG", false),
      mShowHappiness("Show Debug Player Happiness Info", false),
      mInjureOften("Injure Players Frequently", false),
      mEmailItem("Email SubMenu", &mEmail),
      mBudgetChange("Cpu Budget Adjustment Percent", 10, 1, -1, 100),
      mFreeAllPlayers("Make All Players Free Agents", ReleaseAllPlayers),
      mShowDebugText("Show Debug Text", false),
      mShowSafeZone("Show Xbox Safe Zone", false),
      mEmail(0),
      mForceField("Override Field Variation", false),
      mField("Overriden Field Index", 0, 1, 0, 2),
      mForceSky("Override Sky Variation", false),
      mSky("Overriden Sky Index", 0, 1, 0, 4),
      mForceStaff("Override Staff Enable", false),
      mStaffRating("Override Staff Attribs", 30, 10, 30, 100),
      mRecordPad("Enable Pad Recording", false),
      mHappiness(0),
      mSimLog(0),
      mOwnerSim(0),
      mOwnerMode(0),
      mShowFrameRateGraph("Draw Frame Rate Graph", false),
      mVerifyDatabase("Verify Database", VerifyDatabase) {
    AddItem(&mStatPumperItem);
    AddItem(&mReloadLayouts);
    AddItem(&mShowDebugText);
    AddItem(&mUnlockEverything);
    AddItem(&mNextSong);
    AddItem(&mLogAudio);
    AddItem(&mShowHappiness);
    AddItem(&mInjureOften);
    AddItem(&mGoToOffseason);
    AddItem(&mHappinessItem);
    AddItem(&mOwnerModeItem);
    AddItem(&mBudgetChange);
    AddItem(&mSimulateBack);
    AddItem(&mShowFPS);
    AddItem(&mScreenMemory);
    AddItem(&mOtherMemory);
    AddItem(&mTotalMemory);
    AddItem(&mFreeMemory);
    AddItem(&mBankBalance);
    AddItem(&mBigFileSizes);
    AddItem(&mDumpMemory);
    AddItem(&mDumpFrontendMemory);
    AddItem(&mDumpAptMemory);
    AddItem(&mDumpBeastMemory);
    AddItem(&mDumpRosters);
    AddItem(&mDumpUnpackedRosters);
    AddItem(&mSimLogItem);
    AddItem(&mOwnerSimItem);
    AddItem(&mDumpDatabase);
    AddItem(&mOdmTest);
    AddItem(&mTransition);
    AddItem(&mTestTeam);
    AddItem(&mUserTeam);
    AddItem(&mBudgets);
    AddItem(&mManagerRating);
    AddItem(&mGameImpact);
    AddItem(&mFairTrades);
    AddItem(&mCpuTrades);
    AddItem(&mTradeDeadline);
    AddItem(&mForceManagerRating);
    AddItem(&mForcedManagerRating);
    AddItem(&mSoakTest);
    AddItem(&mUseDebugInGame);
    AddItem(&mForceMomentum);
    AddItem(&mMomentum);
    AddItem(&mAddPoints);
    AddItem(&mPoints);
    AddItem(&mEmailItem);
    AddItem(&mRunProgression);
    AddItem(&mFreeAllPlayers);
    AddItem(&mForceField);
    AddItem(&mField);
    AddItem(&mForceSky);
    AddItem(&mSky);
    AddItem(&mForceStaff);
    AddItem(&mStaffRating);
    AddItem(&mRecordPad);
    AddItem(&mShowSafeZone);
    AddItem(&mShowFrameRateGraph);
    AddItem(&mVerifyDatabase);
}

// Shows the switches and numbers as they are, and how much memory the menus use.
void cFEDebugMenu::Enter() {
    cMenuPages::Enter();
    int screens = cFEManager::Get()->GetScreenFactory()->GetScreenMemory();
    int others = cFEManager::Get()->GetScreenFactory()->GetOtherMemory();
    int total = screens + others;
    int unused = cFEManager::Get()->GetScreenFactory()->GetFreeMemory();
    mShowFPS.SetValue(gDrawFPSCounter);
    char text[100];
    sprintf(text, "Screen Memory Usage: %d\n", screens);
    mScreenMemory.CopyLabel(text);
    sprintf(text, "Non-Screen Memory Usage: %d\n", others);
    mOtherMemory.CopyLabel(text);
    sprintf(text, "Total Memory Usage: %d\n", total);
    mTotalMemory.CopyLabel(text);
    sprintf(text, "Total Memory Free: %d\n", unused);
    mFreeMemory.CopyLabel(text);
    mBankBalance.SetValue(gDatabase->GetOwnerFinances()->GetLedger()->GetBalance());
    mBigFileSizes.CopyLabel(GetBigFileSizeText());
    mBudgets.SetValue(gDatabase->GetSavedGameOptions()->mUsesBudget == 1);
    mFairTrades.SetValue(gDatabase->GetSavedGameOptions()->mFairTrades == 1);
    mTradeDeadline.SetValue(gDatabase->GetSavedGameOptions()->mTradeDeadline == 1);
    mForceMomentum.SetValue(gUsesForcedStrength);
    mMomentum.SetValue(gForcedStrength);
    mShowDebugText.SetValue(gDrawDebugText);
    mForceField.SetValue(gForceMowPattern);
    mField.SetValue(gForcedMowPattern);
    mForceSky.SetValue(gForceSky);
    mSky.SetValue(gForcedSky);
    mRecordPad.SetValue(gRecordsControllers);
    mShowSafeZone.SetValue(gDrawXboxSafeZone);
    if (gDatabase->CountLabelRows()) {
        mUserTeam.SetValue(
            gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, gDatabase->GetLabelRowWord(0)));
    }
    mForceManagerRating.SetValue(cFESettings::Get()->mIsManagerShareForced);
    mForcedManagerRating.SetValue(cFESettings::Get()->mForcedManagerShare);
    mTestTeam.SetValue(cFESettings::Get()->mTeamKey);
    mGoToOffseason.SetValue(cFESettings::Get()->mGoesToOffseason);
    mTransition.Choose(cFESettings::Get()->mTestMovie + 1);
    mSoakTest.SetValue(gFEAutoAdvance);
    mOdmTest.SetValue(gOdmTest);
    mLogAudio.SetValue(lbl_8061B98C);
    mShowHappiness.SetValue(gShowHappinessDebug);
    mInjureOften.SetValue(gInjureOften);
    mBudgetChange.SetValue(gComputerBudgetChange);
    mShowFrameRateGraph.SetValue(gDrawFrameRateGraph);
}

// Sets the ratings of everyone on the staff of the user's organization, in the majors and the
// minors. Some are left out: the hitting and the pitching of the managers, the hitting of the
// scouts and the recovery of the trainer.
static void SetStaffRatings(int rating) {
    cDatabaseTableManager* database = gDatabase;
    unsigned int organization = database->CountLabelRows() ? database->GetLabelRowWord(0) : 0;
    if (organization) {
        unsigned int person =
            database->ReadPayloadReferenceByKey(ORG_MLB_HITTINGCOACH_NL, organization);
        if (person) {
            database->WriteTable1IntByKey(HITTINGCOACH_POWER, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_CONTACT, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_BUNTING, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_DISCIPLINE, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MINORS_HITTINGCOACH_NL, organization);
        if (person) {
            database->WriteTable1IntByKey(HITTINGCOACH_POWER, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_CONTACT, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_BUNTING, person, rating);
            database->WriteTable1IntByKey(HITTINGCOACH_DISCIPLINE, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MLB_PITCHINGCOACH_NL, organization);
        if (person) {
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING_2, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_CONTROL, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_CONTACT, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING_3, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MINORS_PITCHINGCOACH_NL, organization);
        if (person) {
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING_2, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_CONTROL, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_CONTACT, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING, person, rating);
            database->WriteTable2IntByKey(PITCHINGCOACH_BUNTING_3, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_TRAINER_NL, organization);
        if (person) {
            database->WriteTable4IntByKey(TRAINER_DURABILITY, person, rating);
            database->WriteTable4IntByKey(TRAINER_ARMSTRENGTH, person, rating);
            database->WriteTable4IntByKey(TRAINER_LEGSTRENGTH, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MLB_MANAGER, organization);
        if (person) {
            database->WriteTable0IntByKey(MANAGER_BASERUNNING, person, rating);
            database->WriteTable0IntByKey(MANAGER_FIELDING, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MINORS_MANAGER, organization);
        if (person) {
            database->WriteTable0IntByKey(MANAGER_BASERUNNING, person, rating);
            database->WriteTable0IntByKey(MANAGER_FIELDING, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MLB_SCOUT_NL, organization);
        if (person) {
            database->WriteTable3IntByKey(SCOUT_PITCHING, person, rating);
            database->WriteTable3IntByKey(SCOUT_BASERUNNING, person, rating);
            database->WriteTable3IntByKey(SCOUT_FIELDING, person, rating);
            database->WriteTable3IntByKey(SCOUT_POTENTIAL, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_MINORS_SCOUT_NL, organization);
        if (person) {
            database->WriteTable3IntByKey(SCOUT_PITCHING, person, rating);
            database->WriteTable3IntByKey(SCOUT_BASERUNNING, person, rating);
            database->WriteTable3IntByKey(SCOUT_FIELDING, person, rating);
            database->WriteTable3IntByKey(SCOUT_POTENTIAL, person, rating);
        }
        person = database->ReadPayloadReferenceByKey(ORG_AMATEUR_SCOUT_NL, organization);
        if (person) {
            database->WriteTable3IntByKey(SCOUT_PITCHING, person, rating);
            database->WriteTable3IntByKey(SCOUT_BASERUNNING, person, rating);
            database->WriteTable3IntByKey(SCOUT_FIELDING, person, rating);
            database->WriteTable3IntByKey(SCOUT_POTENTIAL, person, rating);
        }
    }
}

// Sets the switches and numbers to what the lines say. In a season, the user's club becomes the one
// that was chosen, unless it is one of the special teams, and the staff gets its ratings if
// "Override Staff Enable" is on.
void cFEDebugMenu::Leave() {
    gDrawFPSCounter = mShowFPS.GetValue();
    gDatabase->GetSavedGameOptions()->mUsesBudget = mBudgets.GetValue() ? 1 : 0;
    gDatabase->GetSavedGameOptions()->mFairTrades = mFairTrades.GetValue() ? 1 : 0;
    gDatabase->GetSavedGameOptions()->mTradeDeadline = mTradeDeadline.GetValue() ? 1 : 0;
    gDatabase->GetOwnerFinances()->GetLedger()->SetBalance(mBankBalance.GetValue());
    gUsesForcedStrength = mForceMomentum.GetValue();
    gForcedStrength = mMomentum.GetValue();
    gDrawDebugText = mShowDebugText.GetValue();
    gForceMowPattern = mForceField.GetValue();
    gForcedMowPattern = mField.GetValue();
    gForceSky = mForceSky.GetValue();
    gForcedSky = mSky.GetValue();
    gRecordsControllers = mRecordPad.GetValue();
    gDrawXboxSafeZone = mShowSafeZone.GetValue();
    if (gDatabase->CountLabelRows()) {
        unsigned int team = mUserTeam.GetValue();
        if (!IsSpecialTeam(team))
            gDatabase->SetLabelRowWord(0, gDatabase->GetOrganization(team));
        if (mForceStaff.GetValue())
            SetStaffRatings(mStaffRating.GetValue());
    }
    cFESettings::Get()->mIsManagerShareForced = mForceManagerRating.GetValue();
    cFESettings::Get()->SetForcedManagerShare(mForcedManagerRating.GetValue());
    cFESettings::Get()->mTeamKey = mTestTeam.GetValue();
    cFESettings::Get()->mGoesToOffseason = mGoToOffseason.GetValue();
    cFESettings::Get()->mTestMovie = mTransition.GetChoice() - 1;
    gFEAutoAdvance = mSoakTest.GetValue();
    gOdmTest = mOdmTest.GetValue();
    lbl_8061B98C = mLogAudio.GetValue();
    gShowHappinessDebug = mShowHappiness.GetValue();
    gInjureOften = mInjureOften.GetValue();
    gComputerBudgetChange = mBudgetChange.GetValue();
    gDrawFrameRateGraph = mShowFrameRateGraph.GetValue();
}

// Changes a line or opens a page; the game follows when the page is left.
void cFEDebugMenu::HandleButton(int button) {
    cMenuPages::HandleButton(button);
}

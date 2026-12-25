#include "common/frontend/fedebugmenu.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "gc/exception/bigfilesizes.h"

#include <stdio.h>

// What the lines of the page do.
extern "C" {
void fn_8043FDC0(void);
void fn_8043FDC4(void);
void fn_8043FDC8(void);
void fn_8043FDCC(void);
void fn_8043FDD0(void);
void fn_8043FE44(void);
void fn_8043FE6C(void);
void fn_8043FF1C(void);
void fn_8044025C(void);
void fn_804402D8(void);
void fn_804402DC(void);
void fn_80440340(void);
void fn_80440368(void);
void fn_804403E8(void);
}

// What can be asked for as the film of a celebration: none, "Don't Override", or one of the two.
enum { NUM_TRANSITION_CHOICES = 3 };
extern const char* sTransitionNames[NUM_TRANSITION_CHOICES];

// The switches and numbers of the game that the lines show and change.
extern bool gDrawFPSCounter;
extern bool gDrawDebugText;
extern bool gDrawXboxSafeZone;
extern bool gDrawFrameRateGraph;
extern bool gShowHappinessDebug;
extern bool gInjureOften;
extern int gComputerBudgetChange;
extern bool gUsesForcedStrength;  // the strength of every club is forced to the next number
extern float gForcedStrength;
extern bool lbl_8061B98C;  // nothing reads it
extern bool lbl_8061EAA0;  // the look of the field is forced to the next number
extern int lbl_8061EAA4;
extern bool lbl_8061EAA8;  // the look of the sky is forced to the next number
extern int lbl_8061EAAC;
extern bool gRecordsControllers;  // the controllers are recorded

// Fills the page.
cFEDebugMenu::cFEDebugMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mStatPumperItem("Stat Pumper (Franchise Only)", &mStatPumper),
      mStatPumper(0),
      mReloadLayouts("Reload Layouts (Enter/Exit the screen!)", fn_804402DC),
      mNextSong("Next Song", fn_80440340),
      mSimulateBack("Simulate BACK", fn_80440368),
      mShowFPS("Show FPS", false),
      mScreenMemory(""),
      mOtherMemory(""),
      mTotalMemory(""),
      mFreeMemory(""),
      mBankBalance("Owner Bank Balance", 10000000.0f, 500000.0f, -20000000.0f, 200000000.0f),
      mUnkFCC(""),
      mLoadTime("Current Load Time", 13, 1, 0, 13),
      mBigFileSizes(""),
      mDumpMemory("Perform Memory Dump", fn_8043FDC0),
      mDumpFrontendMemory("Perform FE Mem Class Dump", fn_8043FDC4),
      mDumpBeastMemory("Perform Beast Mem Class Dump", fn_8043FDC8),
      mDumpAptMemory("Perform Apt Mem Class Dump", fn_8043FDCC),
      mDumpRosters("Perform RosterDump", fn_8043FE6C),
      mDumpUnpackedRosters("Perform UncompressedRosterDump", fn_8044025C),
      mSimLogItem("Sim Log Tuning", &mSimLog),
      mOwnerSimItem("Owner Mode Sim Tool", &mOwnerSim),
      mDumpDatabase("Perform Database Dump", fn_804402D8),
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
      mAddPoints("Add Points", fn_8043FDD0),
      mRunProgression("Run Player Progression (Dynasty Only)", fn_8043FE44),
      mOdmTest("ODM Stress Test (Main Menu Only)", false),
      mLogAudio("Enable Audio EVLOG", false),
      mShowHappiness("Show Debug Player Happiness Info", false),
      mInjureOften("Injure Players Frequently", false),
      mEmailItem("Email SubMenu", &mEmail),
      mBudgetChange("Cpu Budget Adjustment Percent", 10, 1, -1, 100),
      mFreeAllPlayers("Make All Players Free Agents", fn_804403E8),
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
      mVerifyDatabase("Verify Database", fn_8043FF1C) {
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
    mBankBalance.SetValue(lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance());
    mBigFileSizes.CopyLabel(GetBigFileSizeText());
    mBudgets.SetValue(lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1);
    mFairTrades.SetValue(lbl_8061930C->GetSavedGameOptions()->mFairTrades == 1);
    mTradeDeadline.SetValue(lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1);
    mForceMomentum.SetValue(gUsesForcedStrength);
    mMomentum.SetValue(gForcedStrength);
    mShowDebugText.SetValue(gDrawDebugText);
    mForceField.SetValue(lbl_8061EAA0);
    mField.SetValue(lbl_8061EAA4);
    mForceSky.SetValue(lbl_8061EAA8);
    mSky.SetValue(lbl_8061EAAC);
    mRecordPad.SetValue(gRecordsControllers);
    mShowSafeZone.SetValue(gDrawXboxSafeZone);
    if (lbl_8061930C->CountLabelRows()) {
        mUserTeam.SetValue(
            lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, lbl_8061930C->GetLabelRowWord(0)));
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
    cDatabaseTableManager* database = lbl_8061930C;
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
    lbl_8061930C->GetSavedGameOptions()->mUsesBudget = mBudgets.GetValue() ? 1 : 0;
    lbl_8061930C->GetSavedGameOptions()->mFairTrades = mFairTrades.GetValue() ? 1 : 0;
    lbl_8061930C->GetSavedGameOptions()->mTradeDeadline = mTradeDeadline.GetValue() ? 1 : 0;
    lbl_8061930C->GetOwnerFinances()->GetLedger()->SetBalance(mBankBalance.GetValue());
    gUsesForcedStrength = mForceMomentum.GetValue();
    gForcedStrength = mMomentum.GetValue();
    gDrawDebugText = mShowDebugText.GetValue();
    lbl_8061EAA0 = mForceField.GetValue();
    lbl_8061EAA4 = mField.GetValue();
    lbl_8061EAA8 = mForceSky.GetValue();
    lbl_8061EAAC = mSky.GetValue();
    gRecordsControllers = mRecordPad.GetValue();
    gDrawXboxSafeZone = mShowSafeZone.GetValue();
    if (lbl_8061930C->CountLabelRows()) {
        unsigned int team = mUserTeam.GetValue();
        if (!IsSpecialTeam(team))
            lbl_8061930C->SetLabelRowWord(0, lbl_8061930C->GetOrganization(team));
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

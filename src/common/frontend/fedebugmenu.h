// fedebugmenu.h: the programmers' menu of the front end, its first page. EA's name for the
// class is not known, and the names are ours (evidence.tsv).
#ifndef FEDEBUGMENU_H
#define FEDEBUGMENU_H

#include "common/debug/debugmenu.h"
#include "common/frontend/emailsubmenu.h"
#include "common/frontend/happytrack.h"
#include "common/frontend/ownermodesubmenu.h"
#include "common/frontend/simyearsubmenu.h"
#include "common/frontend/statpumpersubmenu.h"

class cFEDebugMenu : public cMenuPages {
public:
    cFEDebugMenu(cMenuPages* parent);
    virtual ~cFEDebugMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

    // The MVP points that "Add Points" gives.
    float GetPoints() const { return mPoints.GetValue(); }

private:
    cMenuPageItem mStatPumperItem;           // 0x2E0
    cPlayerStatPumperSubMenu mStatPumper;    // 0x32C
    cMenuAction mReloadLayouts;              // 0xD10
    cMenuAction mNextSong;                   // 0xD5C
    cMenuAction mSimulateBack;               // 0xDA8
    cMenuYesNo mShowFPS;                     // 0xDF4
    cMenuLabel mScreenMemory;                // 0xE48 how much memory the screens use
    cMenuLabel mOtherMemory;                 // 0xE90
    cMenuLabel mTotalMemory;                 // 0xED8
    cMenuLabel mFreeMemory;                  // 0xF20
    cMenuFloat mBankBalance;                 // 0xF68
    cMenuLabel mUnkFCC;                      // 0xFCC empty, and not on the page, like the next
    cMenuInt mLoadTime;                      // 0x1014
    cMenuLabel mBigFileSizes;                // 0x107C
    cMenuAction mDumpMemory;                 // 0x10C4
    cMenuAction mDumpFrontendMemory;         // 0x1110
    cMenuAction mDumpBeastMemory;            // 0x115C
    cMenuAction mDumpAptMemory;              // 0x11A8
    cMenuAction mDumpRosters;                // 0x11F4
    cMenuAction mDumpUnpackedRosters;        // 0x1240
    cMenuPageItem mSimLogItem;               // 0x128C
    cMenuPageItem mOwnerSimItem;             // 0x12D8
    cMenuAction mDumpDatabase;               // 0x1324
    cMenuChoice mTransition;                 // 0x1370
    cMenuYesNo mGoToOffseason;               // 0x13D0
    cMenuPageItem mHappinessItem;            // 0x1424
    cMenuPageItem mOwnerModeItem;            // 0x1470
    cMenuYesNo mBudgets;                     // 0x14BC
    cMenuYesNo mManagerRating;               // 0x1510 nothing reads this one and the next
    cMenuYesNo mGameImpact;                  // 0x1564
    cMenuYesNo mFairTrades;                  // 0x15B8
    cMenuYesNo mCpuTrades;                   // 0x160C nothing reads it
    cMenuYesNo mTradeDeadline;               // 0x1660
    cMenuTeam mTestTeam;                     // 0x16B4
    cMenuTeam mUserTeam;                     // 0x1918
    cMenuYesNo mForceManagerRating;          // 0x1B7C
    cMenuFloat mForcedManagerRating;         // 0x1BD0
    cMenuYesNo mSoakTest;                    // 0x1C34
    cMenuYesNo mUseDebugInGame;              // 0x1C88 nothing reads it
    cMenuYesNo mForceMomentum;               // 0x1CDC
    cMenuFloat mMomentum;                    // 0x1D30
    cMenuAction mUnlockEverything;           // 0x1D94
    cMenuFloat mPoints;                      // 0x1DE0
    cMenuAction mAddPoints;                  // 0x1E44
    cMenuAction mRunProgression;             // 0x1E90
    cMenuYesNo mOdmTest;                     // 0x1EDC
    cMenuYesNo mLogAudio;                    // 0x1F30
    cMenuYesNo mShowHappiness;               // 0x1F84
    cMenuYesNo mInjureOften;                 // 0x1FD8
    cMenuPageItem mEmailItem;                // 0x202C
    cMenuInt mBudgetChange;                  // 0x2078
    cMenuAction mFreeAllPlayers;             // 0x20E0
    cMenuYesNo mShowDebugText;               // 0x212C
    cMenuYesNo mShowSafeZone;                // 0x2180
    cEmailSubMenu mEmail;                    // 0x21D4
    cMenuYesNo mForceField;                  // 0x255C
    cMenuInt mField;                         // 0x25B0
    cMenuYesNo mForceSky;                    // 0x2618
    cMenuInt mSky;                           // 0x266C
    cMenuYesNo mForceStaff;                  // 0x26D4
    cMenuInt mStaffRating;                   // 0x2728
    cMenuYesNo mRecordPad;                   // 0x2790
    cHappinessSubMenu mHappiness;            // 0x27E4
    cSimLogSubMenu mSimLog;                  // 0x2F1C
    cOwnerSimSubMenu mOwnerSim;              // 0x3310
    cOwnerModeSubMenu mOwnerMode;            // 0x36A4
    cMenuYesNo mShowFrameRateGraph;          // 0x4088
    cMenuAction mVerifyDatabase;             // 0x40DC
};

// The debug menu of the front end (gc/exception/main.cpp).
extern cFEDebugMenu* gFEDebugMenu;

// What the lines of the menu do.
void DumpMemory();
void DumpFrontendMemory();
void DumpBeastMemory();
void DumpAptMemory();
void AddMvpPoints();
void RunPlayerProgression();
void DumpRosters();
void VerifyDatabase();
void SimYears();
void DumpUncompressedRosters();
void DumpDatabase();
void ReloadLayouts();
void PlayNextSong();
void SimulateBack();
void ReleaseAllPlayers();

// Where the date is shown while years are simulated: a line in each of the two menus with
// "Sim Year".
extern cMenuAction* gSimDateLabel;
extern cMenuAction* gOwnerSimDateLabel;
// How many years "Sim Year" plays.
extern int gSimYearCount;

#endif

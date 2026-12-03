#include "unk/platformruntime.h"
#include <dolphin/os/OSReset.h>
#include <dolphin/pad.h>

extern "C" int fn_800042B0(int driveState);
extern int lbl_8060F704;
extern int lbl_8060F708[6];

enum ResetRequest {
    RestartRequested = 1,
    HotResetRequested = 2,
    BootMenuRequested = 3
};

// Hides video and dispatches a pending reset when platform polling is enabled.
extern "C" void DispatchPlatformReset()
{
    if (lbl_8060F704 != 0 && GetPlatformPollingGate()) {
        GXAbortFrame();
        GXDrawDone();
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        switch (lbl_8060F704) {
            case RestartRequested:
                OSResetSystem(OS_RESET_RESTART, 1, FALSE);
                break;
            case HotResetRequested:
                OSResetSystem(OS_RESET_HOTRESET, 1, FALSE);
                break;
            case BootMenuRequested:
                OSResetSystem(OS_RESET_HOTRESET, 1, TRUE);
                break;
            default:
                OSResetSystem(OS_RESET_SHUTDOWN, 1, TRUE);
                break;
        }
    }
}

enum {
    FatalDriveStatus = -1,
    FatalDriveState = 4,
    NormalDriveState = 5
};

// Latches a reset on button release and stops pad motors while polling an interrupted disc drive.
extern "C" int PollPlatformResetAndDrive(int, int)
{
    int state = NormalDriveState;
    int motorsStopped = 0;
    int driveStatus;
    do {
        DispatchPlatformReset();
        if (OSGetResetSwitchState()) {
            lbl_8060F708[0] = 1;
        } else if (lbl_8060F708[0] && !lbl_8060F704 && state != FatalDriveState) {
            lbl_8060F704 = state != NormalDriveState ? HotResetRequested : RestartRequested;
        }
        if (!GetPlatformPollingGate())
            break;
        driveStatus = DVDGetDriveStatus();
        state = fn_800042B0(driveStatus);
        if (!motorsStopped && state != NormalDriveState) {
            PADControlMotor(0, PAD_MOTOR_STOP);
            motorsStopped = 1;
            PADControlMotor(1, PAD_MOTOR_STOP);
            PADControlMotor(2, PAD_MOTOR_STOP);
            PADControlMotor(3, PAD_MOTOR_STOP);
        }
    } while (state != NormalDriveState || driveStatus == FatalDriveStatus);
    return 0;
}

enum DiscDriveStatus {
    DiscMissing = 4,
    DiscCoverOpen = 5,
    WrongDisc = 6,
    DiscRetry = 11
};

enum PlatformDriveState {
    CoverOpenDriveState = 0,
    MissingDiscDriveState = 1,
    WrongDiscDriveState = 2,
    RetryDriveState = 3
};

// In progress. Tracks the normalized status and interruption state for the disc drive.
class cPlatformDriveState {
public:
    cPlatformDriveState();
    ~cPlatformDriveState();
    void Reset();

    int mInterruptionActive;
    int mState;
    char mUnk08[4]; // The word before the interface flag is unresolved.
    int mInterfaceActive;
};

extern cPlatformDriveState* lbl_8060F6F8;
extern int lbl_8060F6FC;
extern "C" void fn_800047A8(cPlatformDriveState* state);
void DestroyPlatformDriveState();

// Maps the reported disc failures to the states used by platform polling.
int NormalizeDriveStatus(int driveStatus)
{
    switch (driveStatus) {
        case DiscCoverOpen:
            return CoverOpenDriveState;
        case DiscMissing:
            return MissingDiscDriveState;
        case WrongDisc:
            return WrongDiscDriveState;
        case DiscRetry:
            return RetryDriveState;
        case FatalDriveStatus:
            return FatalDriveState;
        default:
            return NormalDriveState;
    }
}

// Saves the normalized status if a holder exists and reports a disc interruption.
int UpdatePlatformDriveState(int driveStatus)
{
    int state = NormalizeDriveStatus(driveStatus);
    if (lbl_8060F6F8)
        lbl_8060F6F8->mState = state;
    if (state != NormalDriveState)
        return 1;
    return 0;
}

// Replaces the current drive-state holder with a new one.
void CreatePlatformDriveState()
{
    if (lbl_8060F6F8)
        DestroyPlatformDriveState();
    lbl_8060F6F8 = new cPlatformDriveState;
}

// Ends the interruption interface and releases the drive-state holder.
void DestroyPlatformDriveState()
{
    fn_800047A8(lbl_8060F6F8);
    delete lbl_8060F6F8;
    lbl_8060F6F8 = 0;
}

// Starts in the normal drive state with no interruption or pending reset.
cPlatformDriveState::cPlatformDriveState()
{
    mInterfaceActive = 0;
    lbl_8060F6FC = 0;
    mState = NormalDriveState;
    lbl_8060F704 = 0;
    mInterruptionActive = 0;
}

// Clears the cached drive status before the holder goes away.
cPlatformDriveState::~cPlatformDriveState()
{
    Reset();
}

// Restores the active holder's normal state and clears the last reported status.
void cPlatformDriveState::Reset()
{
    lbl_8060F6F8->mState = NormalDriveState;
    lbl_8060F6FC = 0;
}

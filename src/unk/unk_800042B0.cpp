#include "unk/platformruntime.h"
#include <dolphin/os/OSReset.h>
#include <dolphin/pad.h>

extern "C" int fn_801747A0();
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
    if (lbl_8060F704 != 0 && fn_801747A0()) {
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
        if (!fn_801747A0())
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

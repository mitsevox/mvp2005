#include "unk/platformruntime.h"

class cMemHeap;
typedef void* (*PlatformAllocator)(unsigned int size, cMemHeap* heap);

extern "C" PlatformAllocator fn_801747A0();
extern "C" int fn_800042B0(int driveState);
extern int lbl_8060F704;
extern int lbl_8060F708[6];

enum ResetMode {
    Restart = 0,
    HotReset = 1,
    Shutdown = 2
};

enum ResetRequest {
    RestartRequested = 1,
    HotResetRequested = 2,
    BootMenuRequested = 3
};

// Waits for the platform allocator, then hides video before dispatching a pending reset.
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
                OSResetSystem(Restart, 1, 0);
                break;
            case HotResetRequested:
                OSResetSystem(HotReset, 1, 0);
                break;
            case BootMenuRequested:
                OSResetSystem(HotReset, 1, 1);
                break;
            default:
                OSResetSystem(Shutdown, 1, 1);
                break;
        }
    }
}

enum {
    FatalDriveStatus = -1,
    FatalDriveState = 4,
    NormalDriveState = 5,
    StopMotor = 0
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
            PADControlMotor(0, StopMotor);
            motorsStopped = 1;
            PADControlMotor(1, StopMotor);
            PADControlMotor(2, StopMotor);
            PADControlMotor(3, StopMotor);
        }
    } while (state != NormalDriveState || driveStatus == FatalDriveStatus);
    return 0;
}

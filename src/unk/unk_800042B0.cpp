#include "unk/platformruntime.h"
#include "common/ai/general/fieldpoints.h"
#include "common/audio/sndmixer.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/render/native_render_api.h"
#include "eagl/rendercontext.h"
#include <dolphin/os/OSReset.h>
#include <dolphin/pad.h>

enum DiscDriveStatus {
    FatalDriveStatus = -1,
    DiscMissing = 4,
    DiscCoverOpen = 5,
    WrongDisc = 6,
    DiscRetry = 11
};

// The first five are places in the list of messages.
enum PlatformDriveState {
    CoverOpenDriveState = 0,
    MissingDiscDriveState = 1,
    WrongDiscDriveState = 2,
    RetryDriveState = 3,
    FatalDriveState = 4,
    NormalDriveState = 5,
    NumDriveMessages = 5
};

enum ResetRequest {
    RestartRequested = 1,
    HotResetRequested = 2,
    BootMenuRequested = 3
};

// In progress. Tracks the normalized status and interruption state for the disc drive.
class cPlatformDriveState {
public:
    cPlatformDriveState();
    ~cPlatformDriveState();
    void SavePicture();
    void DrawLoadingMessage();
    void ReleasePicture();
    void DrawDiscMessage(int driveStatus);
    void Reset();

    int mInterruptionActive;
    int mState;
    char mUnk08[4]; // The word before the interface flag is unresolved.
    int mInterfaceActive;
};

extern cRenderManager* lbl_8061FEDC;
extern const unsigned short lbl_8060F128[NumDriveMessages][124];
extern const unsigned short lbl_8060F600[];
extern cPlatformDriveState* lbl_8060F6F8;
extern int lbl_8060F6FC;
extern int lbl_8060F704;
extern int lbl_8060F708[6];

int DVDValidErrorState(int driveStatus);
int UpdatePlatformDriveState(int driveStatus);
void CreatePlatformDriveState();
void DestroyPlatformDriveState();
void QuietGame();
void RestoreGameVolume();

// Shows the message for a disc problem and stops the movie and most of the sound meanwhile. Once the disc
// is back, starts them again. Returns the state of the drive.
int HandleDriveStatus(int driveStatus)
{
    lbl_8060F6FC = driveStatus;
    if (UpdatePlatformDriveState(driveStatus)) {
        cFEMoviePlayer::PauseMovie(1);
        if (!lbl_8060F6F8)
            CreatePlatformDriveState();
        QuietGame();
        UpdatePlatformDriveState(driveStatus);
        lbl_8060F6F8->mInterruptionActive = 1;
        lbl_8060F6F8->DrawDiscMessage(driveStatus);
        return lbl_8060F6F8->mState;
    }
    if (lbl_8060F6F8) {
        if (lbl_8060F6F8->mInterruptionActive) {
            lbl_8060F6F8->DrawLoadingMessage();
            lbl_8060F6F8->ReleasePicture();
            lbl_8060F6F8->mInterruptionActive = 0;
            cFEMoviePlayer::PauseMovie(0);
            cFEMoviePlayer::RestartMovie();
            cFEManager::sDrawOnce = 1;
            RestoreGameVolume();
            int state = lbl_8060F6F8->mState;
            if (lbl_8060F6F8)
                DestroyPlatformDriveState();
            return state;
        }
    } else {
        return NormalDriveState;
    }
    return lbl_8060F6F8->mState;
}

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
        state = HandleDriveStatus(driveStatus);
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

// Maps the reported disc failures to the states used by platform polling.
int DVDValidErrorState(int driveStatus)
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
    int state = DVDValidErrorState(driveStatus);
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
    lbl_8060F6F8->ReleasePicture();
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

// Keeps what is on the screen, to draw it behind the message. Only the first message of a disc problem
// does it.
void cPlatformDriveState::SavePicture()
{
    if (!mInterfaceActive && !EAGL::RenderContextExtension::GetScreenClearOptimization()) {
        lbl_8061FEDC->SavePicture();
        mInterfaceActive = 1;
    }
}

// Asks for patience once the disc is back, over the kept picture.
void cPlatformDriveState::DrawLoadingMessage()
{
    lbl_8061FEDC->ShowMessage(lbl_8060F600, 0);
    lbl_8061FEDC->DrawSavedPicture();
}

// Lets go of the kept picture.
void cPlatformDriveState::ReleasePicture()
{
    mInterfaceActive = 0;
    lbl_8061FEDC->ReleaseSavedPicture();
}

// Tells the player what is wrong with the disc.
void cPlatformDriveState::DrawDiscMessage(int driveStatus)
{
    SavePicture();
    lbl_8061FEDC->ShowMessage(lbl_8060F128[DVDValidErrorState(driveStatus)], 1);
}

// Restores the active holder's normal state and clears the last reported status.
void cPlatformDriveState::Reset()
{
    lbl_8060F6F8->mState = NormalDriveState;
    lbl_8060F6FC = 0;
}

// Turns the sound down a little every time the disc problem is seen, until it is silent.
void QuietGame()
{
    if (cTunablesList::Exists()) {
        cSndMixer* mixer = cSndMixer::Find(kMixerNameHash);
        if (mixer) {
            int volume = mixer->GetMasterVolume() * 19 / 20 - 1;
            if (volume < 0)
                volume = 0;
            mixer->SetMasterVolume(volume);
        }
    }
}

// Turns the sound back up.
void RestoreGameVolume()
{
    if (cTunablesList::Exists()) {
        cSndMixer* mixer = cSndMixer::Find(kMixerNameHash);
        if (mixer)
            mixer->SetMasterVolume(100);
    }
}

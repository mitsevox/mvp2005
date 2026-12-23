// The disc drive and the reset button: the message for a disc problem, and restarting the console. The game
// asks for both while it waits for a file.
#include "unk/platformruntime.h"
#include "common/ai/general/fieldpoints.h"
#include "common/audio/sndmixer.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/render/native_render_api.h"
#include "eagl/rendercontext.h"
#include <dolphin/os/OSReset.h>
#include <dolphin/pad.h>

// The answers of the SDK that mean a problem.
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

// What the reset button leads to, once it is let go.
enum ResetRequest {
    RestartRequested = 1,
    HotResetRequested = 2,
    BootMenuRequested = 3
};

// What the game knows about the disc drive while there is a problem. It exists only then.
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
    char mUnk08[4]; // Not read or written by this file.
    int mPictureSaved; // Set while the screen from before the message is kept.
};

extern cRenderManager* lbl_8061FEDC;
extern const unsigned short kDriveMessages[NumDriveMessages][124];
extern const unsigned short kLoadingMessage[];
extern cPlatformDriveState* gDriveState;
extern int gLastDriveStatus;
extern int gResetRequest;
extern int gResetButtonHeld;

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
    gLastDriveStatus = driveStatus;
    if (UpdatePlatformDriveState(driveStatus)) {
        cFEMoviePlayer::PauseMovie(1);
        if (!gDriveState)
            CreatePlatformDriveState();
        QuietGame();
        UpdatePlatformDriveState(driveStatus);
        gDriveState->mInterruptionActive = 1;
        gDriveState->DrawDiscMessage(driveStatus);
        return gDriveState->mState;
    }
    if (gDriveState) {
        if (gDriveState->mInterruptionActive) {
            gDriveState->DrawLoadingMessage();
            gDriveState->ReleasePicture();
            gDriveState->mInterruptionActive = 0;
            cFEMoviePlayer::PauseMovie(0);
            cFEMoviePlayer::RestartMovie();
            cFEManager::sDrawOnce = 1;
            RestoreGameVolume();
            int state = gDriveState->mState;
            if (gDriveState)
                DestroyPlatformDriveState();
            return state;
        }
    } else {
        return NormalDriveState;
    }
    return gDriveState->mState;
}

// Hides video and dispatches a pending reset when platform polling is enabled.
extern "C" void DispatchPlatformReset()
{
    if (gResetRequest != 0 && GetPlatformPollingGate()) {
        GXAbortFrame();
        GXDrawDone();
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        switch (gResetRequest) {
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
            gResetButtonHeld = 1;
        } else if (gResetButtonHeld && !gResetRequest && state != FatalDriveState) {
            gResetRequest = state != NormalDriveState ? HotResetRequested : RestartRequested;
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
    if (gDriveState)
        gDriveState->mState = state;
    if (state != NormalDriveState)
        return 1;
    return 0;
}

// Replaces the current drive-state holder with a new one.
void CreatePlatformDriveState()
{
    if (gDriveState)
        DestroyPlatformDriveState();
    gDriveState = new cPlatformDriveState;
}

// Lets go of the kept picture and of the holder.
void DestroyPlatformDriveState()
{
    gDriveState->ReleasePicture();
    delete gDriveState;
    gDriveState = 0;
}

// Starts in the normal drive state with no interruption or pending reset.
cPlatformDriveState::cPlatformDriveState()
{
    mPictureSaved = 0;
    gLastDriveStatus = 0;
    mState = NormalDriveState;
    gResetRequest = 0;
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
    if (!mPictureSaved && !EAGL::RenderContextExtension::GetScreenClearOptimization()) {
        lbl_8061FEDC->SavePicture();
        mPictureSaved = 1;
    }
}

// Asks for patience once the disc is back, over the kept picture.
void cPlatformDriveState::DrawLoadingMessage()
{
    lbl_8061FEDC->ShowMessage(kLoadingMessage, 0);
    lbl_8061FEDC->DrawSavedPicture();
}

// Lets go of the kept picture.
void cPlatformDriveState::ReleasePicture()
{
    mPictureSaved = 0;
    lbl_8061FEDC->ReleaseSavedPicture();
}

// Tells the player what is wrong with the disc.
void cPlatformDriveState::DrawDiscMessage(int driveStatus)
{
    SavePicture();
    lbl_8061FEDC->ShowMessage(kDriveMessages[DVDValidErrorState(driveStatus)], 1);
}

// Restores the active holder's normal state and clears the last reported status.
void cPlatformDriveState::Reset()
{
    gDriveState->mState = NormalDriveState;
    gLastDriveStatus = 0;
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

// The disc drive and the reset button: the message for a disc problem, and restarting the console. The game
// asks for both while it waits for a file.
#include "common/main/tp.h"
#include "unk/platformruntime.h"
#include "common/ai/general/fieldpoints.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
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

extern cRenderManager* gRenderManager;

// A message has room for this many characters with its end, which is what the longest one takes.
enum { DRIVE_MESSAGE_LENGTH = 124 };

// The character in the names of the game and of the console.
enum { TRADE_MARK = 0x2122 };

// What the player is told about the disc, by PlatformDriveState.
unsigned short gDriveMessages[NumDriveMessages][DRIVE_MESSAGE_LENGTH] = {
    {
        'T', 'h', 'e', ' ', 'D', 'i', 's', 'c', ' ', 'C', 'o', 'v', 'e', 'r', ' ', 'i', 's', ' ', 'o', 'p',
        'e', 'n', '.', ' ', ' ', 'I', 'f', ' ', 'y', 'o', 'u', '\n',
        'w', 'a', 'n', 't', ' ', 't', 'o', ' ', 'c', 'o', 'n', 't', 'i', 'n', 'u', 'e', ' ', 't', 'h', 'e',
        ' ', 'g', 'a', 'm', 'e', ',', '\n',
        'p', 'l', 'e', 'a', 's', 'e', ' ', 'c', 'l', 'o', 's', 'e', ' ', 't', 'h', 'e', ' ', 'D', 'i', 's',
        'c', ' ', 'C', 'o', 'v', 'e', 'r', '.', 0
    },
    {
        'P', 'l', 'e', 'a', 's', 'e', ' ', 'i', 'n', 's', 'e', 'r', 't', ' ', 't', 'h', 'e', '\n',
        'M', 'V', 'P', ' ', 'B', 'a', 's', 'e', 'b', 'a', 'l', 'l', TRADE_MARK, ' ', '2', '0', '0', '5', '\n',
        'G', 'a', 'm', 'e', ' ', 'D', 'i', 's', 'c', '.', 0
    },
    {
        'P', 'l', 'e', 'a', 's', 'e', ' ', 'i', 'n', 's', 'e', 'r', 't', ' ', 't', 'h', 'e', '\n',
        'M', 'V', 'P', ' ', 'B', 'a', 's', 'e', 'b', 'a', 'l', 'l', TRADE_MARK, ' ', '2', '0', '0', '5', '\n',
        'G', 'a', 'm', 'e', ' ', 'D', 'i', 's', 'c', '.', 0
    },
    {
        'T', 'h', 'e', ' ', 'G', 'a', 'm', 'e', ' ', 'D', 'i', 's', 'c', ' ', 'c', 'o', 'u', 'l', 'd', ' ',
        'n', 'o', 't', '\n',
        'b', 'e', ' ', 'r', 'e', 'a', 'd', '.', ' ', 'P', 'l', 'e', 'a', 's', 'e', ' ', 'r', 'e', 'a', 'd',
        '\n',
        't', 'h', 'e', ' ', 'N', 'i', 'n', 't', 'e', 'n', 'd', 'o', ' ', 'G', 'a', 'm', 'e', 'C', 'u', 'b',
        'e', TRADE_MARK, '\n',
        'I', 'n', 's', 't', 'r', 'u', 'c', 't', 'i', 'o', 'n', ' ', 'B', 'o', 'o', 'k', 'l', 'e', 't', '\n',
        'f', 'o', 'r', ' ', 'm', 'o', 'r', 'e', ' ', 'i', 'n', 'f', 'o', 'r', 'm', 'a', 't', 'i', 'o', 'n',
        '.', 0
    },
    {
        'A', 'n', ' ', 'e', 'r', 'r', 'o', 'r', ' ', 'h', 'a', 's', ' ', 'o', 'c', 'c', 'u', 'r', 'r', 'e',
        'd', '.', '\n',
        'T', 'u', 'r', 'n', ' ', 't', 'h', 'e', ' ', 'p', 'o', 'w', 'e', 'r', ' ', 'o', 'f', 'f', ' ', 'a',
        'n', 'd', ' ', 'r', 'e', 'f', 'e', 'r', '\n',
        't', 'o', ' ', 't', 'h', 'e', ' ', 'N', 'i', 'n', 't', 'e', 'n', 'd', 'o', ' ', 'G', 'a', 'm', 'e',
        'C', 'u', 'b', 'e', TRADE_MARK, '\n',
        'I', 'n', 's', 't', 'r', 'u', 'c', 't', 'i', 'o', 'n', ' ', 'B', 'o', 'o', 'k', 'l', 'e', 't', ' ',
        'f', 'o', 'r', ' ', 'f', 'u', 'r', 't', 'h', 'e', 'r', '\n',
        'i', 'n', 's', 't', 'r', 'u', 'c', 't', 'i', 'o', 'n', 's', '.', 0
    }
};

// What the screen says while the game goes on loading.
unsigned short gLoadingMessage[DRIVE_MESSAGE_LENGTH] = {
    'P', 'l', 'e', 'a', 's', 'e', ' ', 'w', 'a', 'i', 't', ' ', 'w', 'h', 'i', 'l', 'e', '\n',
    'M', 'V', 'P', ' ', 'B', 'a', 's', 'e', 'b', 'a', 'l', 'l', TRADE_MARK, ' ', '2', '0', '0', '5', ' ', 'l',
    'o', 'a', 'd', 's', '.', 0
};

// What the game knows about a problem with the disc, or 0 when there is none.
cPlatformDriveState* gDriveState = 0;
// The last answer of the disc drive. Nothing reads it.
int gLastDriveStatus = 0;
// Nothing reads or writes it.
int gUnk8060F700 = 1;
// How to restart the console (a ResetRequest), or 0 for no restart.
int gResetRequest = 0;
// Set once the reset button is pressed, so that the game sees it let go. Nothing clears it.
int gResetButtonHeld = 0;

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
    return state != NormalDriveState;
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
        gRenderManager->SavePicture();
        mPictureSaved = 1;
    }
}

// Asks for patience once the disc is back, over the kept picture.
void cPlatformDriveState::DrawLoadingMessage()
{
    gRenderManager->ShowMessage(gLoadingMessage, 0);
    gRenderManager->DrawSavedPicture();
}

// Lets go of the kept picture.
void cPlatformDriveState::ReleasePicture()
{
    mPictureSaved = 0;
    gRenderManager->ReleaseSavedPicture();
}

// Tells the player what is wrong with the disc.
void cPlatformDriveState::DrawDiscMessage(int driveStatus)
{
    SavePicture();
    gRenderManager->ShowMessage(gDriveMessages[DVDValidErrorState(driveStatus)], 1);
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

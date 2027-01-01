// controllers.cpp: starts the controllers, reads them once a frame and answers the game's
// questions about them. The file name is ours (docs/filemap.md).
#include "common/main/tp.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/animlib/animgraph.h"
#include "common/debug/debughitpage.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptrecord.h"
#include "common/debug/debugpages.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/camera/cameraview.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/input/controllers.h"
#include "common/input/padinput.h"
#include "common/input/padinputmanager.h"
#include "gamelib/gamelib.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/corelib/libnode.h"
#include "gc/exception/maingameloop.h"
#include "realcore/realmath.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/synctask.h"
#include <math.h>

extern const float kPadAngleNone = 2.0f * M_PI;
extern const float kPadAngleRight = 0.0f;
extern const float kPadAngleUpRight = -M_PI / 4.0f;
extern const float kPadAngleUp = -M_PI / 2.0f;
extern const float kPadAngleUpLeft = -3.0f * M_PI / 4.0f;
extern const float kPadAngleLeft = M_PI;
extern const float kPadAngleDownLeft = 3.0f * M_PI / 4.0f;
extern const float kPadAngleDown = M_PI / 2.0f;
extern const float kPadAngleDownRight = M_PI / 4.0f;
extern const float kUnusedPadAngle = M_PI; // nothing reads it

cPadInputManager* gPadInputManager = 0;

// The set of controls that counts now, and the one that takes its place at the next update.
int gControlSet = CONTROLS_MENU;
static int gQueuedControlSet = CONTROLS_MENU;

// The way the camera looks from above, for the next sample.
static float gViewHeading = 0.0f;
int gUnusedControllerWord = 1; // nothing reads it
static int gRumbleEnabled = 1;
static int gControllersReady = 0;

// Set while a screen deals with the controllers itself, so that no update looks for a missing one: the
// menu that gives them to the teams, the screen for a missing one, and a replay's question whether to
// end its preview.
bool gSharingControllers = false;
// How many controllers were plugged in at the last update, -1 before the first.
static int gConnectedControllers = -1;
static int gControllerUpdates = 0;
int gForceControllerChange = -1; // above -1 every update reports a change; nothing sets it

// When each control counts.
int gControlSets[NUM_ALL_CONTROLS] = {
    // 0
    CONTROLS_ALWAYS,
    // 1
    CONTROLS_GAME | CONTROLS_MENU,
    // 2 to 4
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    // 5
    CONTROLS_GAME | CONTROLS_MENU,
    // 6 to 24
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    CONTROLS_MENU,
    // 25
    CONTROLS_GAME | CONTROLS_MENU,
    // 26
    CONTROLS_MENU,
    // 27
    CONTROLS_GAME,
    // 28
    CONTROLS_DEBUG_MENU,
    // 29
    CONTROLS_MENU,
    // 30
    CONTROLS_DEBUG_MENU,
    // 31
    CONTROLS_REPLAY,
    // 32 to 45
    CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU,
    CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU,
    CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU,
    CONTROLS_DEBUG_MENU, CONTROLS_DEBUG_MENU,
    // 46 to 57
    CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU,
    CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU,
    CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU,
    CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU,
    // 58 to 89
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME,
    // 90 to 93
    CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU, CONTROLS_GAME | CONTROLS_MENU,
    CONTROLS_GAME | CONTROLS_MENU,
    // 94 to 112
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME,
    // 113 to 115
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    // 116 to 117
    CONTROLS_GAME, CONTROLS_GAME,
    // 118
    CONTROLS_GAME | CONTROLS_MENU,
    // 119
    CONTROLS_GAME,
    // 120 to 130
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    // 131 to 150
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME,
    // 151 to 160
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU, CONTROLS_MENU,
    // 161 to 215
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME,
    // 216 to 235
    CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY,
    CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY,
    CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY,
    CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY, CONTROLS_REPLAY,
    // 236 to 264
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME, CONTROLS_GAME,
    // 265
    CONTROLS_ALWAYS,
};

// What each control is for. It goes into the pad with every read.
int gControlGroups[NUM_ALL_CONTROLS] = {
    // 0 to 161
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE,
    // 162 to 174
    GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING,
    GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING,
    GROUP_PITCHING,
    // 175
    GROUP_NONE,
    // 176 to 178
    GROUP_PITCHING, GROUP_PITCHING, GROUP_PITCHING,
    // 179 to 183
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    // 184 to 186
    GROUP_BATTING, GROUP_BATTING, GROUP_BATTING,
    // 187 to 191
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    // 192 to 199
    GROUP_FIELDING, GROUP_FIELDING, GROUP_FIELDING, GROUP_FIELDING, GROUP_FIELDING, GROUP_FIELDING,
    GROUP_FIELDING, GROUP_FIELDING,
    // 200 to 203
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    // 204 to 214
    GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING,
    GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING, GROUP_RUNNING,
    // 215 to 236
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
    // 237 to 260
    GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS,
    GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS,
    GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS,
    GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS, GROUP_BUTTONS,
    // 261 to 265
    GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE, GROUP_NONE,
};

// Makes the four controllers.
cPad::cPad() {
    gPadInputManager = new ((cMemHeap*)0) cNativePadInputManager;
    gPadInputManager->InitializeDevices();
    gControllersReady = 1;
}

// Shuts down controller devices before releasing the input manager.
cPad::~cPad() {
    gPadInputManager->ShutdownDevices();
    delete gPadInputManager;
    gPadInputManager = 0;
}

// Advances the registered devices without new hardware input.
void AdvanceControllerSamplesWithoutInput() {
    gPadInputManager->AdvanceSamplesWithoutInput();
}

// Clears device samples and resets the controller update count.
void ClearControllerSamples() {
    gPadInputManager->ClearSamples(-1, -1);
    gControllerUpdates = 0;
}

// Begins a hardware sample once the controller manager has been initialized.
void BeginControllerSample() {
    if (gControllersReady) {
        gPadInputManager->BeginDeviceSamples();
    }
}

// Reads every controller, notes which way the camera looks, and tells the game when a controller
// that it needs is gone or when one was plugged in or out.
void UpdateControllers(const cCameraView* camera) {
    if (!gControllersReady)
        return;
    gControllerUpdates++;
    gPadInputManager->SaveSamples(-1, -1);
    gPadInputManager->ReadSamples(-1, -1);

    if (camera) {
        COORD3 ahead, up, side;
        camera->CopyViewAxes(&ahead, &up, &side);
        // A camera that looks straight down has no direction ahead: the top of its picture serves.
        const float tolerance = 0.00001f;
        if (Abs(ahead.x) < tolerance && Abs(ahead.z) < tolerance)
            gViewHeading = atan2f(up.x, up.z);
        else
            gViewHeading = atan2f(ahead.x, ahead.z);
    } else {
        gViewHeading = 0.0f;
    }

    if (gGameLoop) {
        cTPScene* scene = gFirstGameLoop->mScenes[0];
        bool checkControllers = !gSharingControllers;
        if (scene && checkControllers && scene->mPlayers[0]) {
            bool changed = false;
            if (ConfirmDisconnectedController(0) > -1)
                changed = true;
            int connected = CountConnectedControllers();
            if (connected != gConnectedControllers && gConnectedControllers != -1)
                changed = true;
            if (changed || gForceControllerChange > -1) {
                cControllerInsertedRemovedEvent event;
                RaiseEvent(&scene->mSceneEventNode, CONTROLLEREVENT_INSERTEDREMOVED, &event, 0, 0);
            }
        }
    }
    gConnectedControllers = CountConnectedControllers();
    if (gControlSet != gQueuedControlSet)
        gControlSet = gQueuedControlSet;
}

// Services the task queue and sampling while controller connections settle.
void WaitForControllerSample() {
    unsigned int start = TIMER_gettick();
    unsigned int lastTick = start;
    do {
        unsigned int tick = TIMER_gettick();
        if (tick != lastTick) {
            SYNCTASK_run(0);
            gPadInputManager->SaveSamples(-1, -1);
            gPadInputManager->ReadDeviceSamples(1);
        }
        lastTick = tick;
    } while (lastTick - start <= 4);
}

// Checks again after allowing the hardware state to settle, returning -1 when no slot qualifies.
int ConfirmDisconnectedController(int checkHardware) {
    if (FindDisconnectedController(checkHardware) != -1) {
        WaitForControllerSample();
        return FindDisconnectedController(checkHardware);
    }
    return -1;
}

// Whether a number is that of a controller.
static inline bool IsControllerSlot(int slot) {
    return slot >= -1 && slot < NUM_CONTROLLERS;
}

// Finds a controller that a team of the game needs and that is not plugged in; -1 when there is
// none. In the two showdowns each player has a scene of their own, side by side: there away is the
// controller of the first scene's player and home that of the second's.
int FindDisconnectedController(int checkHardware) {
    bool searched = false;
    if (gGameLoop) {
        cTPScene** scenes = gFirstGameLoop->mScenes;
        if (scenes[0]) {
            int home = -1;
            int away;
            cGameSettings* settings = scenes[0]->mBackend->mSettings;
            if (settings->mSceneType == kSceneTypeHomeRunShowdown
                || settings->mSceneType == kSceneTypePitcherShowdown) {
                away = settings->GetController(TEAM_AWAY);
                if (away == -1)
                    away = settings->GetController(TEAM_HOME);
                if (scenes[1]) {
                    cGameSettings* other = scenes[1]->mBackend->mSettings;
                    home = other->GetController(TEAM_AWAY);
                    if (home == -1)
                        home = other->GetController(TEAM_HOME);
                }
            } else {
                home = settings->GetController(TEAM_HOME);
                away = settings->GetController(TEAM_AWAY);
            }
            if (IsControllerSlot(home) && home != -1
                && !CheckControllerAvailable(home, checkHardware))
                return home;
            if (IsControllerSlot(away) && away != -1
                && !CheckControllerAvailable(away, checkHardware))
                return away;
            searched = true;
        }
    }
    if (!searched) {
        cGameSettings* settings = gGameStore->mGames[0]->mSettings;
        int home = settings->GetController(TEAM_HOME);
        int away = settings->GetController(TEAM_AWAY);
        if (IsControllerSlot(home) && home != -1
            && !CheckControllerAvailable(home, checkHardware))
            return home;
        if (IsControllerSlot(away) && away != -1
            && !CheckControllerAvailable(away, checkHardware))
            return away;
    }
    return -1;
}

// Selects separate dead-zone thresholds for the stick axes.
void UsePerAxisControllerDeadZone() {
    gUseRadialDeadZone = 0;
}

// Selects a stick dead zone based on the combined axis magnitude.
void UseRadialControllerDeadZone() {
    gUseRadialDeadZone = 1;
}

// Polls the manager status hook used by the hardware startup loop.
int QueryControllerManagerStatus(int* status) {
    return gPadInputManager->QueryStatus(status);
}

// Would give a player a controller. This build has nothing to do for it.
void AssignController(int slot, int player) {
}

// Maps a logical slot to its device slot. This build uses the same numbering for both.
int MapControllerSlot(int slot) {
    return slot;
}

// Allows controller rumble requests to reach the active devices.
void EnableControllerRumble() {
    gRumbleEnabled = 1;
}

// Stops every controller that shakes, and lets none shake until the next EnableControllerRumble.
void DisableControllerRumble() {
    if (gControllersReady) {
        gRumbleEnabled = 0;
        int count = GetControllerDeviceCount();
        for (int slot = 0; slot < count; ++slot) {
            if (GetControllerDevice(slot)->IsConnected())
                GetControllerDevice(slot)->EnableRumble(0);
        }
    }
}

// Shakes a controller for a number of frames, or stops it.
void StartControllerRumble(int slot, int kind, int frames, float strength) {
    int ticks = frames * gFrameStep;
    int device = MapControllerSlot(slot);
    if (gRumbleEnabled && device != -1 && (kind != RUMBLE_GAME || IsRumbleAllowed(slot))) {
        if (kind == RUMBLE_STOP) {
            ticks = -1;
            strength = 0.0f;
        }
        gPadInputManager->GetPad(device)->EnableRumble(1);
        gPadInputManager->GetPad(device)->StartLightRumble(strength, ticks);
    }
}

// Counts slots whose attached device reports an active connection.
int CountConnectedControllers() {
    int count = 0;
    for (int slot = 0; slot < GetControllerDeviceCount(); slot++) {
        if (GetControllerDevice(slot)->IsConnected()) {
            count++;
        }
    }
    return count;
}

// Returns the slot's connection status and can request a fresh hardware check.
int CheckControllerAvailable(int slot, int checkHardware) {
    int available = 0;
    if (slot != -1) {
        cPadInput* pad = GetControllerDevice(MapControllerSlot(slot));
        if (pad->mConnectionCheckDisabled == 0) {
            if (checkHardware) {
                available = pad->CheckConnection();
            } else {
                available = pad->IsConnected();
            }
        }
    }
    return available;
}

// Whether a controller can shake.
int ControllerHasRumble(int slot) {
    if (slot == -1)
        return 0;
    return GetControllerDevice(MapControllerSlot(slot))->HasRumble();
}

// Tests a nonzero enabled control value. A slot of -1 has no input.
int IsControllerControlActive(int slot, int control) {
    if (slot != -1) {
        int mask = gControlSets[control];
        if ((gControlSet & mask) || mask == CONTROLS_ALWAYS) {
            float input = ReadMappedControllerValue(slot, control);
            return input != 0.0f;
        }
    }
    return 0;
}

// Reads an enabled analog control. An unavailable control gives a neutral value of zero.
float ReadControllerValue(int slot, int control) {
    if (slot != -1) {
        int mask = gControlSets[control];
        if ((gControlSet & mask) || mask == CONTROLS_ALWAYS) {
            return ReadMappedControllerValue(slot, control);
        }
    }
    return 0.0f;
}

// Reads an enabled control angle in radians. A full turn marks an unavailable angle.
float ReadControllerAngle(int slot, int control) {
    if (slot != -1) {
        int mask = gControlSets[control];
        if ((gControlSet & mask) || mask == CONTROLS_ALWAYS) {
            return ReadMappedControllerAngle(slot, control);
        }
    }
    return kPadAngleNone;
}

// Reads the word of the pad library for a controller. Nothing in this build ever writes that word,
// so the menus, which ask while they look for a pointer, get 0.
int GetControllerBackendWord(int slot) {
    slot = MapControllerSlot(slot);
    if (slot != -1)
        return gPadInputManager->GetPad(slot)->GetBackendWord();
    return 0;
}

// The way the camera looked when a controller was last read; 0 without a controller.
float GetSampledViewHeading(int slot) {
    if (slot == -1)
        return 0.0f;
    return gPadInputManager->GetPad(MapControllerSlot(slot))->GetViewHeading();
}

// Returns the cached view heading for the next hardware sample.
float GetControllerViewHeading() {
    return gViewHeading;
}

// Reduces the directed difference to the nearest equivalent angle.
inline float WrapPadAngleDifference(float to, float from)
{
    float difference = to - from;
    difference -= (float)floor(difference * (float)(1.0 / (2.0 * M_PI)) + 0.5f) * (float)(2.0 * M_PI);
    return difference;
}

// Compares the shortest angular separation with the caller's tolerance in radians.
bool IsPadAngleWithinTolerance(float from, float to, float tolerance)
{
    return Abs(WrapPadAngleDifference(to, from)) < tolerance;
}

// Tests whether the headings are separated by less than one eighth of a turn.
bool IsPadAngleWithinEighthTurn(float from, float to)
{
    return Abs(WrapPadAngleDifference(to, from)) < M_PI / 4.0f;
}

// Whether the player with a controller has its shaking on. Outside a game everyone has.
bool IsRumbleAllowed(int slot) {
    cTPScene* scene = gFirstGameLoop->mScenes[0];
    if (scene && scene->mBackend && scene->mBackend->mSettings)
        return scene->mBackend->mSettings->GetRumble(slot) == 1;
    return true;
}

// Returns the number of occupied device slots, including any device awaiting a connection.
int GetControllerDeviceCount() {
    return gPadInputManager->CountDevices();
}

// Returns the device registered in a controller slot.
cPadInput* GetControllerDevice(int slot) {
    return gPadInputManager->GetDevice(slot);
}

// The value of a control on the controller of a slot; 0 without a controller.
float ReadMappedControllerValue(int slot, int control) {
    float value = 0.0f;
    if (slot != -1) {
        cPadInput* pad = gPadInputManager->GetPad(MapControllerSlot(slot));
        pad->mControlGroup = gControlGroups[control];
        value = pad->ReadControl(control);
    }
    return value;
}

// The angle of a control's stick on the controller of a slot; kPadAngleNone without a controller.
float ReadMappedControllerAngle(int slot, int control) {
    float angle = kPadAngleNone;
    if (slot != -1) {
        cPadInput* pad = gPadInputManager->GetPad(MapControllerSlot(slot));
        pad->mControlGroup = gControlGroups[control];
        angle = pad->ReadControlAngle(control);
    }
    return angle;
}

// Queues a control mask and suppresses the current mask until the next update.
void QueueControlSet(int mask) {
    if ((gControlSet == 0 || gQueuedControlSet == gControlSet) && gControlSet != mask) {
        gControlSet = 0;
        gQueuedControlSet = mask;
    }
}

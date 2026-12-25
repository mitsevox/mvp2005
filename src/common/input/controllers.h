// controllers.h: the players' controllers as the rest of the game sees them: which are plugged in,
// what a control of the game reads, and the shaking. A slot is 0 to 3, or -1 for no controller.
// All names but cPad are ours (evidence.tsv).
#ifndef CONTROLLERS_H
#define CONTROLLERS_H

class cCameraView;
class cPadInput;
class cPadInputManager;

// Which controls count: each control belongs to one or more of these.
enum eControlSet {
    CONTROLS_ALWAYS = -1,
    CONTROLS_GAME = 1,
    CONTROLS_MENU = 2,
    CONTROLS_DEBUG_MENU = 4,
    CONTROLS_REPLAY = 8
};

// What a control is for.
enum eControlGroup {
    GROUP_NONE = -1,
    GROUP_PITCHING = 0,
    GROUP_FIELDING = 1,
    GROUP_BATTING = 2,
    GROUP_RUNNING = 3,
    GROUP_BUTTONS = 4 // the buttons themselves
};

enum { NUM_ALL_CONTROLS = 266 };

// The controls that have a name so far. A control's number is its place in the mapping table
// (padinput.cpp). For a whole stick or the whole cross ReadControllerValue gives how far it is
// pushed, ReadControllerAngle the way.
enum eControl {
    CONTROL_RIGHT_STICK = 58,
    CONTROL_LEFT_STICK = 59,
    CONTROL_CROSS_Y = 60, // up and down
    CONTROL_CROSS_X = 61, // to the sides
    CONTROL_DEBUG_CAMERA_MOVE = 65,
    CONTROL_DEBUG_CAMERA_TURN = 66,
    CONTROL_KEEP_ARGUING = 93, // pressed again and again while a manager argues
    CONTROL_PREVIEW_UNUSED = 94, // up to 102 the page that previews an animation; it drops this one
    CONTROL_PREVIEW_HEADING = 95,
    CONTROL_PREVIEW_PITCH = 96,
    CONTROL_PREVIEW_BACK = 97,
    CONTROL_PREVIEW_PLAY = 98,
    CONTROL_PREVIEW_FORWARD = 99,
    CONTROL_PREVIEW_DISTANCE = 100,
    CONTROL_PREVIEW_PREVIOUS = 101,
    CONTROL_PREVIEW_NEXT = 102,
    CONTROL_THROW_PITCH_1 = 103, // the five pitches: 162 to 166 pick one, these hold it to throw
    CONTROL_THROW_PITCH_2 = 104,
    CONTROL_THROW_PITCH_3 = 105,
    CONTROL_THROW_PITCH_4 = 106,
    CONTROL_THROW_PITCH_5 = 107,
    CONTROL_PAST_PITCHES_CLOSE = 113,
    CONTROL_PAST_PITCHES_PREVIOUS = 114,
    CONTROL_PAST_PITCHES_NEXT = 115,
    CONTROL_PITCH_AIM = 116,
    CONTROL_DEFENSIVE_COVERAGE = 117,
    CONTROL_QUICK_MENU = 119,
    CONTROL_PICK_PITCH_1 = 162,
    CONTROL_PICK_PITCH_2 = 163,
    CONTROL_PICK_PITCH_3 = 164,
    CONTROL_PICK_PITCH_4 = 165,
    CONTROL_PICK_PITCH_5 = 166,
    CONTROL_PICKOFF_FIRST = 167,
    CONTROL_PICKOFF_SECOND = 168,
    CONTROL_PICKOFF_THIRD = 169,
    CONTROL_PITCHOUT = 170,
    CONTROL_AIM_FAR = 171,
    CONTROL_INTENTIONAL_WALK = 172,
    CONTROL_THROW_AT_BATTER = 173,
    CONTROL_PAST_PITCHES_OPEN = 174,
    CONTROL_PICKOFF_FIRST_2 = 176, // the same three picks with another button held
    CONTROL_PICKOFF_SECOND_2 = 177,
    CONTROL_PICKOFF_THIRD_2 = 178,
    CONTROL_SWING_AIM = 179,
    CONTROL_FIELDER_MOVE = 188,
    CONTROL_FIELDER_RIGHT_STICK = 189,
    CONTROL_RUNNER_SLIDE = 201, // the way a runner slides
    CONTROL_RUNNER_LEAD = 202   // a step off the base or back, for one runner or for all
};

// How a controller shakes.
enum eRumbleKind {
    RUMBLE_STOP = 0,
    RUMBLE_GAME = 1 // only for a player who has the shaking on in the game's settings
};

// Starts the controllers and stops them.
class cPad {
public:
    cPad();
    virtual ~cPad();
};

// The ways a stick can be pushed, in radians, and the angle that says there is none.
extern const float kPadAngleNone;
extern const float kPadAngleRight;
extern const float kPadAngleUpRight;
extern const float kPadAngleUp;
extern const float kPadAngleUpLeft;
extern const float kPadAngleLeft;
extern const float kPadAngleDownLeft;
extern const float kPadAngleDown;
extern const float kPadAngleDownRight;

extern cPadInputManager* gPadInputManager;
extern int gControlSet;
extern bool gSharingControllers;
extern int gUseRadialDeadZone;

void AdvanceControllerSamplesWithoutInput();
void ClearControllerSamples();
void BeginControllerSample();
// Once a frame. The camera tells which way a stick moves a player; it may be null.
void UpdateControllers(const cCameraView* camera);
void WaitForControllerSample();
int ConfirmDisconnectedController(int checkHardware);
int FindDisconnectedController(int checkHardware);
void UsePerAxisControllerDeadZone();
void UseRadialControllerDeadZone();
int QueryControllerManagerStatus(int* status);
void AssignController(int slot, int player);
int MapControllerSlot(int slot);
void EnableControllerRumble();
void DisableControllerRumble();
void StartControllerRumble(int slot, int kind, int frames, float strength);
int CountConnectedControllers();
int CheckControllerAvailable(int slot, int checkHardware);
int ControllerHasRumble(int slot);
int IsControllerControlActive(int slot, int control);
float ReadControllerValue(int slot, int control);
float ReadControllerAngle(int slot, int control);
int GetControllerBackendWord(int slot);
float GetSampledViewHeading(int slot);
float GetControllerViewHeading();
bool IsPadAngleWithinTolerance(float from, float to, float tolerance);
bool IsPadAngleWithinEighthTurn(float from, float to);
bool IsRumbleAllowed(int slot);
int GetControllerDeviceCount();
cPadInput* GetControllerDevice(int slot);
float ReadMappedControllerValue(int slot, int control);
float ReadMappedControllerAngle(int slot, int control);
void QueueControlSet(int set);
unsigned int ReadPadBackendWord();

#endif

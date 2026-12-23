// The GameCube's controllers: what is pressed, where the sticks are, and the rumble motor.
#include "gc/nativepad.h"
#include "unk/platformruntime.h"
#include "common/ai/general/basedirections.h"
#include "common/clamp.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include <dolphin/pad.h>
#include <string.h>

float GetControllerViewHeading();

extern const char* gPadBackendName;
extern int gUseRadialDeadZone;
extern PADStatus gLastPadStatus[PAD_MAX_CONTROLLERS];
extern PADStatus gPadStatus[PAD_MAX_CONTROLLERS];

// A direction of a stick is an axis of its own and never goes below zero.
#define NOT_BELOW_ZERO(value) ((value) < 0.0f ? 0.0f : (value))
// Takes the first part of an axis away and stretches the rest over the whole range again.
#define REMOVE_DEAD_ZONE(value, zone) ((value) < (zone) ? 0.0f : ((value) - (zone)) * (1.0f / (1.0f - (zone))))

// What the motor code counts in.
enum {
    RUMBLE_NO_END = -1,
    MAX_MOTOR_FRAMES = 120, // the motor runs no longer than two seconds at a time
    MOTOR_REST_FRAMES = 5,
    MAX_MOTOR_POWER = 0xFFFF
};

// The bit of each controller port in the SDK's masks, and its number.
static const unsigned int kPortMasks[PAD_MAX_CONTROLLERS] = {
    PAD_CHAN0_BIT, PAD_CHAN1_BIT, PAD_CHAN2_BIT, PAD_CHAN3_BIT
};
static const int kPortChannels[PAD_MAX_CONTROLLERS] = { 0, 1, 2, 3 };

// How far a stick is pushed before it counts, when the dead zone is a circle. The constant reads itself while
// it is still 0, so it becomes -0.2. The scale and the square are worked out from the 0, so they are 1 and 0.
// There is no dead zone then, and 0.2 is added to the length of every push.
static const float kRadialDeadZone = kRadialDeadZone - 0.2f;
static const float kRadialScale = 1.0f / (1.0f - kRadialDeadZone);
static const float kRadialDeadZoneSquared = kRadialDeadZone * kRadialDeadZone;
// Nothing reads this copy of the name.
static const char* const kBackendName = gPadBackendName;

// Sets the sampling interval and opens the requested controller ports.
extern "C" int InitializeNativePadBackend(cPadInput** pads, int count)
{
    SISetSamplingRate(1);
    for (int i = 0; i < count; ++i)
        pads[i] = new ((cMemHeap*)0) cNativePad(i);
    return count;
}

// The manager already releases the ports individually.
extern "C" void ShutdownNativePadBackend()
{
}

// Starts with the motor off and calibrates the pad. mMotorRest is not set.
cNativePad::cNativePad(int port)
{
    mPort = port;
    mRumbleChanged = 0;
    mRumbleEnabled = 0;
    mStrongFrames = RUMBLE_NO_END;
    mStrongRumble = 0.0f;
    mLightFrames = RUMBLE_NO_END;
    mLightRumble = 0.0f;
    mMotorFrames = 0;
    mMotor = 0;
    MEM_fill(gLastPadStatus, 0, sizeof(gLastPadStatus));
    MEM_fill(gPadStatus, 0, sizeof(gPadStatus));
    PADRecalibrate(kPortMasks[mPort]);
}

// Gives the pad's buttons their axes, and changes the controls that other consoles have different
// buttons for. The numbers below NUM_CONTROLS are controls of the game; their names are not known.
void cNativePad::SetConsoleMappings()
{
    mMappings[NUM_CONTROLS + PAD_START] = cPadMapping(AXIS_START, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_Z] = cPadMapping(AXIS_Z, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_A] = cPadMapping(AXIS_A, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_X] = cPadMapping(AXIS_X, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_B] = cPadMapping(AXIS_B, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_Y] = cPadMapping(AXIS_Y, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_L] = cPadMapping(AXIS_L, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_R] = cPadMapping(AXIS_R, PAD_VALUE);
    // The pad has no buttons for these.
    mMappings[NUM_CONTROLS + 9] = cPadMapping(PAD_NONE, PAD_READ_NONE);
    mMappings[NUM_CONTROLS + 10] = cPadMapping(PAD_NONE, PAD_READ_NONE);
    mMappings[NUM_CONTROLS + 11] = cPadMapping(PAD_NONE, PAD_READ_NONE);
    mMappings[NUM_CONTROLS + 12] = cPadMapping(PAD_NONE, PAD_READ_NONE);
    mMappings[NUM_CONTROLS + PAD_UP] = cPadMapping(AXIS_UP, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_DOWN] = cPadMapping(AXIS_DOWN, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_LEFT] = cPadMapping(AXIS_LEFT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_RIGHT] = cPadMapping(AXIS_RIGHT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_STICK_RIGHT] = cPadMapping(AXIS_STICK_RIGHT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_STICK_LEFT] = cPadMapping(AXIS_STICK_LEFT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_STICK_UP] = cPadMapping(AXIS_STICK_UP, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_STICK_DOWN] = cPadMapping(AXIS_STICK_DOWN, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_CSTICK_RIGHT] = cPadMapping(AXIS_CSTICK_RIGHT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_CSTICK_LEFT] = cPadMapping(AXIS_CSTICK_LEFT, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_CSTICK_UP] = cPadMapping(AXIS_CSTICK_UP, PAD_VALUE);
    mMappings[NUM_CONTROLS + PAD_CSTICK_DOWN] = cPadMapping(AXIS_CSTICK_DOWN, PAD_VALUE);
    mMappings[29] = cPadMapping(PAD_Z, PAD_HELD, PAD_START, PAD_PRESSED, PAD_BOTH);
    mMappings[30] = cPadMapping(PAD_Z, PAD_HELD, PAD_START, PAD_PRESSED, PAD_BOTH);
    mMappings[27] = cPadMapping(PAD_Z, PAD_HELD, PAD_START, PAD_PRESSED, PAD_BOTH);
    mMappings[28] = cPadMapping(PAD_Z, PAD_HELD, PAD_START, PAD_PRESSED, PAD_BOTH);
    mMappings[31] = cPadMapping(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    mMappings[32] = cPadMapping(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    mMappings[76] = cPadMapping(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    mMappings[77] = cPadMapping(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    mMappings[80] = cPadMapping(PAD_CSTICK_LEFT, PAD_PRESSED);
    mMappings[81] = cPadMapping(PAD_CSTICK_RIGHT, PAD_PRESSED);
    mMappings[88] = cPadMapping(PAD_CSTICK_LEFT, PAD_HELD);
    mMappings[89] = cPadMapping(PAD_CSTICK_RIGHT, PAD_HELD);
    mMappings[38] = cPadMapping(PAD_CSTICK_LEFT, PAD_FAST_REPEAT);
    mMappings[39] = cPadMapping(PAD_CSTICK_RIGHT, PAD_FAST_REPEAT);
    mMappings[2] = cPadMapping(PAD_B, PAD_PRESSED);
    mMappings[3] = cPadMapping(PAD_Y, PAD_PRESSED);
    mMappings[18] = cPadMapping(PAD_CSTICK_LEFT, PAD_FAST_REPEAT, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[19] = cPadMapping(PAD_CSTICK_LEFT, PAD_RELEASED, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[20] = cPadMapping(PAD_CSTICK_RIGHT, PAD_FAST_REPEAT, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[21] = cPadMapping(PAD_CSTICK_RIGHT, PAD_RELEASED, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[22] = cPadMapping(PAD_CSTICK_UP, PAD_FAST_REPEAT, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[23] = cPadMapping(PAD_CSTICK_UP, PAD_RELEASED, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[26] = cPadMapping(PAD_Z, PAD_HELD);
    mMappings[116] = cPadMapping(PAD_STICK_PUSH, PAD_VALUE, PAD_NONE, PAD_READ_NONE, PAD_FIRST_ONLY, 1.2f);
    mMappings[167] = cPadMapping(PAD_L, PAD_HELD, PAD_X, PAD_PRESSED, PAD_BOTH);
    mMappings[168] = cPadMapping(PAD_L, PAD_HELD, PAD_Y, PAD_PRESSED, PAD_BOTH);
    mMappings[169] = cPadMapping(PAD_L, PAD_HELD, PAD_B, PAD_PRESSED, PAD_BOTH);
    mMappings[197] = cPadMapping(PAD_R, PAD_HELD);
    mMappings[198] = cPadMapping(PAD_R, PAD_PRESSED);
    mMappings[190] = cPadMapping(PAD_Z, PAD_PRESSED);
    mMappings[199] = cPadMapping(PAD_Z, PAD_PRESSED);
    mMappings[117] = cPadMapping(PAD_L, PAD_HELD);
    mMappings[166] = cPadMapping(PAD_R, PAD_PRESSED);
    mMappings[172] = cPadMapping(PAD_L, PAD_HELD, PAD_UP, PAD_PRESSED, PAD_BOTH);
    mMappings[173] = cPadMapping(PAD_L, PAD_HELD, PAD_DOWN, PAD_PRESSED, PAD_BOTH);
    mMappings[185] = cPadMapping(PAD_Z, PAD_HELD, PAD_A, PAD_HELD, PAD_BOTH);
    mMappings[184] = cPadMapping(PAD_A, PAD_PRESSED, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[180] = cPadMapping(PAD_A, PAD_RELEASED, PAD_NONE, PAD_READ_NONE, PAD_FIRST_WITHOUT_SECOND);
    mMappings[206] = cPadMapping(PAD_B, PAD_HELD, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[207] = cPadMapping(PAD_RIGHT, PAD_HELD, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[208] = cPadMapping(PAD_UP, PAD_HELD, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[209] = cPadMapping(PAD_LEFT, PAD_HELD, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[210] = cPadMapping(PAD_DOWN, PAD_HELD, PAD_Z, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    mMappings[213] = cPadMapping(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    mMappings[214] = cPadMapping(PAD_Z, PAD_HELD, PAD_B, PAD_HELD, PAD_BOTH);
    mMappings[212] = cPadMapping(PAD_R, PAD_HELD);
    mMappings[211] = cPadMapping(PAD_L, PAD_HELD);
    mMappings[174] = cPadMapping(PAD_Z, PAD_HELD, PAD_CSTICK_PUSH, PAD_VALUE, PAD_BOTH);
    mMappings[113] = cPadMapping(PAD_Z, PAD_RELEASED);
    mMappings[114] = cPadMapping(PAD_CSTICK_LEFT, PAD_PRESSED);
    mMappings[115] = cPadMapping(PAD_CSTICK_RIGHT, PAD_PRESSED);
    mMappings[119] = cPadMapping(PAD_Z, PAD_HELD, PAD_CROSS_PUSH, PAD_VALUE, PAD_SECOND_WITH_FIRST);
    mMappings[120] = cPadMapping(PAD_Z, PAD_RELEASED);
    mMappings[121] = cPadMapping(PAD_Z, PAD_HELD, PAD_UP, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[122] = cPadMapping(PAD_Z, PAD_HELD, PAD_DOWN, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[123] = cPadMapping(PAD_Z, PAD_HELD, PAD_LEFT, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[124] = cPadMapping(PAD_Z, PAD_HELD, PAD_LEFT, PAD_RELEASED, PAD_BOTH);
    mMappings[125] = cPadMapping(PAD_Z, PAD_HELD, PAD_RIGHT, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[126] = cPadMapping(PAD_Z, PAD_HELD, PAD_RIGHT, PAD_RELEASED, PAD_BOTH);
    mMappings[127] = cPadMapping(PAD_Z, PAD_HELD, PAD_L, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[128] = cPadMapping(PAD_Z, PAD_HELD, PAD_L, PAD_RELEASED, PAD_BOTH);
    mMappings[129] = cPadMapping(PAD_Z, PAD_HELD, PAD_R, PAD_FAST_REPEAT, PAD_BOTH);
    mMappings[130] = cPadMapping(PAD_Z, PAD_HELD, PAD_R, PAD_RELEASED, PAD_BOTH);
    mMappings[57] = cPadMapping(PAD_Z, PAD_PRESSED);
    mMappings[118] = cPadMapping(PAD_Z, PAD_HELD, PAD_X, PAD_PRESSED, PAD_BOTH);
    mMappings[181] = cPadMapping(PAD_Z, PAD_HELD, PAD_STICK_LEFT, PAD_PRESSED, PAD_BOTH);
    mMappings[182] = cPadMapping(PAD_Z, PAD_HELD, PAD_STICK_RIGHT, PAD_PRESSED, PAD_BOTH);
    mMappings[186] = cPadMapping(PAD_B, PAD_PRESSED);
    mMappings[91] = cPadMapping(PAD_B, PAD_PRESSED);
    mMappings[92] = cPadMapping(PAD_B, PAD_PRESSED);
    mMappings[93] = cPadMapping(PAD_B, PAD_HELD);
}

// Reads the pad. Every port is read when the first is asked for. A pad that was just plugged in is reset
// first. One that did not answer this time leaves the axes of the state alone. The caller passes ten states in
// turn, so they are those of ten samples ago. AXIS_ANY is never cleared, so it stays set in a state that had an
// input once.
void cNativePad::SampleState(void* destination)
{
    PadState* state = (PadState*)destination;
    if (mPort == 0) {
        PADRead(gPadStatus);
        PADClampCircle(gPadStatus);
    }
    PADStatus* sample = &gPadStatus[mPort];
    PADStatus* last = &gLastPadStatus[mPort];
    int answered = 1;
    int error = sample->err;
    if (error == PAD_ERR_NONE) {
        if (last->err == PAD_ERR_NO_CONTROLLER) {
            MEM_fill(last, 0, sizeof(PADStatus));
            if (PADReset(kPortMasks[mPort]))
                last->err = error;
            else
                last->err = PAD_ERR_NO_CONTROLLER;
        } else {
            MEM_copy(last, sample, sizeof(PADStatus));
        }
    } else if (error == PAD_ERR_NOT_READY) {
        MEM_fill(last, 0, sizeof(PADStatus));
        if (last->err != PAD_ERR_NOT_READY)
            last->err = error;
    } else if (error == PAD_ERR_NO_CONTROLLER) {
        MEM_fill(last, 0, sizeof(PADStatus));
        if (last->err != PAD_ERR_NO_CONTROLLER)
            last->err = error;
        PADReset(kPortMasks[mPort]);
    } else if (error == PAD_ERR_TRANSFER) {
        answered = 0;
    }

    state->mConnected = last->err == PAD_ERR_NONE || last->err == PAD_ERR_TRANSFER;
    state->mViewHeading = GetControllerViewHeading();
    if (answered) {
        state->mAxes[AXIS_RIGHT] = last->button & PAD_BUTTON_RIGHT ? 1.0f : 0.0f;
        state->mAxes[AXIS_LEFT] = last->button & PAD_BUTTON_LEFT ? 1.0f : 0.0f;
        state->mAxes[AXIS_DOWN] = last->button & PAD_BUTTON_DOWN ? 1.0f : 0.0f;
        state->mAxes[AXIS_UP] = last->button & PAD_BUTTON_UP ? 1.0f : 0.0f;
        state->mAxes[AXIS_Z] = last->button & PAD_TRIGGER_Z ? 1.0f : 0.0f;
        state->mAxes[AXIS_A] = last->button & PAD_BUTTON_A ? 1.0f : 0.0f;
        state->mAxes[AXIS_B] = last->button & PAD_BUTTON_B ? 1.0f : 0.0f;
        state->mAxes[AXIS_X] = last->button & PAD_BUTTON_X ? 1.0f : 0.0f;
        state->mAxes[AXIS_Y] = last->button & PAD_BUTTON_Y ? 1.0f : 0.0f;
        state->mAxes[AXIS_START] = last->button & PAD_BUTTON_START ? 1.0f : 0.0f;
        state->mAxes[AXIS_L] = (unsigned int)last->triggerLeft / 150.0f;
        state->mAxes[AXIS_R] = (unsigned int)last->triggerRight / 150.0f;
        state->mAxes[AXIS_STICK_RIGHT] = last->stickX > 0 ? last->stickX / 55.0f : 0.0f;
        state->mAxes[AXIS_STICK_LEFT] = last->stickX < 0 ? last->stickX / -55.0f : 0.0f;
        state->mAxes[AXIS_STICK_UP] = last->stickY > 0 ? last->stickY / 55.0f : 0.0f;
        state->mAxes[AXIS_STICK_DOWN] = last->stickY < 0 ? last->stickY / -55.0f : 0.0f;
        state->mAxes[AXIS_CSTICK_RIGHT] = last->substickX > 0 ? last->substickX / 43.0f : 0.0f;
        state->mAxes[AXIS_CSTICK_LEFT] = last->substickX < 0 ? last->substickX / -43.0f : 0.0f;
        state->mAxes[AXIS_CSTICK_UP] = last->substickY > 0 ? last->substickY / 43.0f : 0.0f;
        state->mAxes[AXIS_CSTICK_DOWN] = last->substickY < 0 ? last->substickY / -43.0f : 0.0f;

        int axis;
        if (!gUseRadialDeadZone) {
            state->mAxes[AXIS_L] = REMOVE_DEAD_ZONE(state->mAxes[AXIS_L], 0.4f);
            state->mAxes[AXIS_R] = REMOVE_DEAD_ZONE(state->mAxes[AXIS_R], 0.4f);
            for (axis = AXIS_STICK_RIGHT; axis <= AXIS_CSTICK_DOWN;) {
                float& right = state->mAxes[axis++];
                float& left = state->mAxes[axis++];
                float& up = state->mAxes[axis++];
                float& down = state->mAxes[axis++];
                right = REMOVE_DEAD_ZONE(right, 0.7f);
                left = REMOVE_DEAD_ZONE(left, 0.7f);
                up = REMOVE_DEAD_ZONE(up, 0.7f);
                down = REMOVE_DEAD_ZONE(down, 0.7f);
            }
        } else {
            state->mAxes[AXIS_L] = REMOVE_DEAD_ZONE(state->mAxes[AXIS_L], 0.4f);
            state->mAxes[AXIS_R] = REMOVE_DEAD_ZONE(state->mAxes[AXIS_R], 0.4f);
            for (axis = AXIS_STICK_RIGHT; axis <= AXIS_CSTICK_DOWN;) {
                float& right = state->mAxes[axis++];
                float& left = state->mAxes[axis++];
                float& up = state->mAxes[axis++];
                float& down = state->mAxes[axis++];
                float x = right - left;
                float y = up - down;
                float xSquared = x * x;
                float ySquared = y * y;
                if (xSquared + ySquared < kRadialDeadZoneSquared) {
                    right = left = up = down = 0.0f;
                } else {
                    float length = MIN(Sqrt(xSquared + ySquared), 1.0f);
                    float scale = (length - kRadialDeadZone) * kRadialScale;
                    right = CLAMP(NOT_BELOW_ZERO(x) * scale, 0.0f, 1.0f);
                    left = CLAMP(NOT_BELOW_ZERO(-x) * scale, 0.0f, 1.0f);
                    up = CLAMP(NOT_BELOW_ZERO(y) * scale, 0.0f, 1.0f);
                    down = CLAMP(NOT_BELOW_ZERO(-y) * scale, 0.0f, 1.0f);
                }
            }
        }

        for (int i = AXIS_ANY + 1; i < NUM_AXES; i++) {
            if (state->mAxes[i] > 0.0f) {
                state->mAxes[AXIS_ANY] = 1.0f;
                break;
            }
        }
    }
    UpdateRumble();
}

// Counts the rumble's frames and tells the motor about a change. The motor only knows on and off, and it
// gets a rest after two seconds.
void cNativePad::UpdateRumble()
{
    if (mMotorFrames > 0)
        ++mMotorFrames;
    if (mMotorRest > 0)
        --mMotorRest;
    if (mRumbleEnabled) {
        if (mStrongFrames > 0) {
            --mStrongFrames;
        } else if (mStrongFrames == 0) {
            mStrongFrames = RUMBLE_NO_END;
            mRumbleChanged = 1;
            mStrongRumble = 0.0f;
        }
        if (mLightFrames > 0) {
            --mLightFrames;
        } else if (mLightFrames == 0) {
            mLightFrames = RUMBLE_NO_END;
            mRumbleChanged = 1;
            mLightRumble = 0.0f;
        }
    }
    if (IsConnected()) {
        if ((mMotorFrames > MAX_MOTOR_FRAMES && mMotor) ||
            (mMotorFrames > 0 && mStrongFrames <= 0 && mLightFrames <= 0)) {
            mMotorFrames = 0;
            PADControlMotor(kPortChannels[mPort], PAD_MOTOR_STOP);
            mMotor = 0;
            mMotorRest = MOTOR_REST_FRAMES;
            mRumbleChanged = 0;
        } else if (mRumbleChanged) {
            int strong = (int)(mStrongRumble * 65535.0f);
            int light = 0;
            if (mLightRumble > 0.0f)
                light = (int)(mLightRumble * 8192.0f) + 16348;
            int power = CLAMP(strong + light, 0, MAX_MOTOR_POWER);
            if ((float)power == 0.0f)
                mMotorFrames = 0;
            else if (mMotorFrames > MAX_MOTOR_FRAMES)
                power = 0;
            if (power == 0) {
                PADControlMotor(kPortChannels[mPort], PAD_MOTOR_STOP);
                mMotorRest = MOTOR_REST_FRAMES;
            } else if (!mMotor) {
                PADControlMotor(kPortChannels[mPort], PAD_MOTOR_RUMBLE);
            }
            mMotor = power;
            mRumbleChanged = 0;
        }
    } else {
        mRumbleChanged = 0;
    }
}

// Starts the strong rumble, unless the motor runs or rests.
void cNativePad::StartStrongRumble(float strength, int frames)
{
    if (mRumbleEnabled) {
        if (mMotorFrames == 0 && mMotorRest <= 0) {
            mStrongFrames = frames;
            mMotorFrames = 1;
            mRumbleChanged = 1;
            mStrongRumble = strength;
        }
        mMotorRest = MOTOR_REST_FRAMES;
    }
}

// The same for the light one, with the strength held between 0 and 1.
void cNativePad::StartLightRumble(float strength, int frames)
{
    if (mRumbleEnabled) {
        if (mMotorFrames == 0 && mMotorRest <= 0) {
            mLightFrames = frames;
            mMotorFrames = 1;
            mRumbleChanged = 1;
            strength = CLAMP(strength, 0.0f, 1.0f);
            mLightRumble = strength;
        }
        mMotorRest = MOTOR_REST_FRAMES;
    }
}

// Allows the rumble or forbids it. A change ends the rumble that is on.
void cNativePad::EnableRumble(int enabled)
{
    if (mRumbleEnabled != enabled) {
        mRumbleEnabled = enabled;
        mStrongRumble = 0.0f;
        mLightRumble = 0.0f;
        mRumbleChanged = 1;
    }
}

// Starts with no pad and nothing pressed.
cSampledPad::cSampledPad()
{
    memset(&mState, 0, sizeof(mState));
}

// The room that a kept state takes.
int cSampledPad::GetStateSize()
{
    return sizeof(mState);
}

// Puts a kept state back, as if it was just sampled.
void cSampledPad::SetState(const void* state)
{
    mState = *(const PadState*)state;
}

// Returns the connection status captured by the backend.
int cSampledPad::IsConnected()
{
    return mState.mConnected;
}

// Bounds iteration over the backend’s axis samples.
int cSampledPad::GetAxisCount()
{
    return NUM_AXES;
}

// Reads one native sampled axis.
float cSampledPad::GetAxis(int axis)
{
    return mState.mAxes[axis];
}

// Replaces one sampled axis during playback.
void cSampledPad::SetAxis(int axis, float value)
{
    mState.mAxes[axis] = value;
}

// Gives the axis of a button of the pad. Other numbers are not buttons and come back as they are.
int cSampledPad::GetButtonAxis(int button)
{
    if (button <= 0)
        return button;
    if (button > NUM_PAD_BUTTONS)
        return button;
    return mMappings[NUM_CONTROLS + button].mFirst;
}

// Returns the backend identifier shared by both native pad variants.
const char* cSampledPad::GetBackendName()
{
    return gPadBackendName;
}

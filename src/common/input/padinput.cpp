// padinput.cpp: cPadInput, one controller: which buttons stand for which control of the game, and
// what each did in the last sample. The file name is ours (docs/filemap.md).
#include "common/input/padinput.h"
#include "common/input/controllers.h"
#include "common/clamp.h"
#include "gamelib/gamelib.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include <math.h>

unsigned int cPadInput::sBackendWord;

// How far a stick has to go before it counts: 1 measures the push, 0 each of its two lines.
int gUseRadialDeadZone = 1;
int gUnusedPadWord = 0; // nothing reads it

// Fills the next entry of the mapping table: the two buttons behind a control, how each is read, and
// how they make one value. The scale stays at its starting value of 1.
#define MAP_BUTTONS(first, firstRead, second, secondRead, combine) \
    mMappings[control].mFirst = first; \
    mMappings[control].mSecond = second; \
    mMappings[control].mCombine = combine; \
    mMappings[control].mFirstRead = firstRead; \
    mMappings[control++].mSecondRead = secondRead

// The same for a control with one button.
#define MAP_BUTTON(button, read) \
    MAP_BUTTONS(button, read, PAD_NONE, PAD_READ_NONE, PAD_FIRST_ONLY)

// Gives each control of the game its buttons, then each button the control of its own. The console
// changes those that its pad needs differently.
void cPadInput::Initialize() {
    mEdgeHoldFrames = 9;
    mFirstRepeatDelay = 20;
    mRepeatInterval = 20;
    mAccelerateAfterCount = 3;
    mFastRepeatInterval = 5;
    mConnectionCheckDisabled = 0;
    MEM_fill(mSampleState, 0, sizeof(mSampleState));
    mSampleFrame = 0;
    mUnk1554 = 0;

    int control = 0;
    // 0: any button
    MAP_BUTTONS(PAD_ANY, PAD_HELD, PAD_ANY, PAD_HELD, PAD_FIRST_ONLY);
    // 1 to 32: the menus, and what opens the debug menu
    MAP_BUTTON(PAD_A, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTON(PAD_B, PAD_PRESSED);
    MAP_BUTTON(PAD_X, PAD_PRESSED);
    MAP_BUTTON(PAD_START, PAD_PRESSED);
    MAP_BUTTONS(PAD_UP, PAD_FAST_REPEAT, PAD_STICK_UP, PAD_FAST_REPEAT, PAD_EITHER);
    MAP_BUTTONS(PAD_UP, PAD_RELEASED, PAD_STICK_UP, PAD_RELEASED, PAD_EITHER);
    MAP_BUTTONS(PAD_DOWN, PAD_FAST_REPEAT, PAD_STICK_DOWN, PAD_FAST_REPEAT, PAD_EITHER);
    MAP_BUTTONS(PAD_DOWN, PAD_RELEASED, PAD_STICK_DOWN, PAD_RELEASED, PAD_EITHER);
    MAP_BUTTONS(PAD_LEFT, PAD_FAST_REPEAT, PAD_STICK_LEFT, PAD_FAST_REPEAT, PAD_EITHER);
    MAP_BUTTONS(PAD_LEFT, PAD_RELEASED, PAD_STICK_LEFT, PAD_RELEASED, PAD_EITHER);
    MAP_BUTTONS(PAD_RIGHT, PAD_FAST_REPEAT, PAD_STICK_RIGHT, PAD_FAST_REPEAT, PAD_EITHER);
    MAP_BUTTONS(PAD_RIGHT, PAD_RELEASED, PAD_STICK_RIGHT, PAD_RELEASED, PAD_EITHER);
    MAP_BUTTON(PAD_L, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_L, PAD_RELEASED);
    MAP_BUTTON(PAD_R, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_R, PAD_RELEASED);
    MAP_BUTTON(PAD_L2, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_L2, PAD_RELEASED);
    MAP_BUTTON(PAD_R2, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_R2, PAD_RELEASED);
    MAP_BUTTON(PAD_R3, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_R3, PAD_RELEASED);
    MAP_BUTTON(PAD_L3, PAD_RELEASED);
    MAP_BUTTONS(PAD_Z, PAD_PRESSED, PAD_NONE, PAD_PRESSED, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_PRESSED, PAD_R3, PAD_READ_NONE, PAD_BOTH);
    // 33 to 45: the debug menu
    MAP_BUTTON(PAD_A, PAD_RELEASED);
    MAP_BUTTON(PAD_UP, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_DOWN, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_LEFT, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_RIGHT, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_L2, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_R2, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_B, PAD_PRESSED);
    MAP_BUTTON(PAD_R, PAD_PRESSED);
    MAP_BUTTON(PAD_X, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_LEFT, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_RIGHT, PAD_FAST_REPEAT, PAD_BOTH);
    // 46 to 49: the replay backward, forward and fast
    MAP_BUTTON(PAD_L, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTON(PAD_B, PAD_VALUE);
    MAP_BUTTON(PAD_X, PAD_VALUE);
    // 50 to 55: the replay camera moved by hand
    MAP_BUTTONS(PAD_STICK_DOWN, PAD_VALUE, PAD_STICK_UP, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTONS(PAD_STICK_RIGHT, PAD_VALUE, PAD_STICK_LEFT, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTONS(PAD_CSTICK_DOWN, PAD_VALUE, PAD_CSTICK_UP, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTONS(PAD_CSTICK_RIGHT, PAD_VALUE, PAD_CSTICK_LEFT, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTON(PAD_UP, PAD_VALUE);
    MAP_BUTTON(PAD_DOWN, PAD_VALUE);
    // 56: the replay goes on or stands still; 57: the next camera
    MAP_BUTTON(PAD_A, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    // 58 to 64: the sticks and the cross as a whole, and three buttons held
    MAP_BUTTON(PAD_CSTICK_PUSH, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_PUSH, PAD_VALUE);
    MAP_BUTTONS(PAD_DOWN, PAD_VALUE, PAD_UP, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTONS(PAD_RIGHT, PAD_VALUE, PAD_LEFT, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTON(PAD_X, PAD_HELD);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    MAP_BUTTON(PAD_B, PAD_HELD);
    // 65 to 75: the debug camera
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_CSTICK_PUSH, PAD_VALUE, PAD_SECOND_WITHOUT_FIRST);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_STICK_PUSH, PAD_VALUE, PAD_SECOND_WITHOUT_FIRST);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_CROSS_Y, PAD_VALUE, PAD_SECOND_WITHOUT_FIRST);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_CSTICK_ANGLE, PAD_VALUE, PAD_SECOND_WITH_FIRST);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_CROSS_Y, PAD_VALUE, PAD_SECOND_WITH_FIRST);
    MAP_BUTTONS(PAD_RIGHT, PAD_HELD, PAD_L, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_LEFT, PAD_HELD, PAD_L, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTON(PAD_Z, PAD_HELD);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_CSTICK_X, PAD_VALUE, PAD_SECOND_WITH_FIRST);
    // 76 to 93. 90 skips a scene, 91 sends the manager out to argue
    MAP_BUTTON(PAD_L3, PAD_PRESSED);
    MAP_BUTTON(PAD_R3, PAD_PRESSED);
    MAP_BUTTON(PAD_L, PAD_PRESSED);
    MAP_BUTTON(PAD_R, PAD_PRESSED);
    MAP_BUTTON(PAD_L2, PAD_PRESSED);
    MAP_BUTTON(PAD_R2, PAD_PRESSED);
    MAP_BUTTON(PAD_L, PAD_RELEASED);
    MAP_BUTTON(PAD_R, PAD_RELEASED);
    MAP_BUTTON(PAD_L2, PAD_RELEASED);
    MAP_BUTTON(PAD_R2, PAD_RELEASED);
    MAP_BUTTON(PAD_L, PAD_HELD);
    MAP_BUTTON(PAD_R, PAD_HELD);
    MAP_BUTTON(PAD_L2, PAD_HELD);
    MAP_BUTTON(PAD_R2, PAD_HELD);
    MAP_BUTTON(PAD_A, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    // 94 to 112. Up to 102 they work the page that previews an animation
    MAP_BUTTONS(PAD_Z, PAD_PRESSED, PAD_START, PAD_PRESSED, PAD_EITHER);
    MAP_BUTTONS(PAD_CSTICK_RIGHT, PAD_VALUE, PAD_CSTICK_LEFT, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTONS(PAD_CSTICK_UP, PAD_VALUE, PAD_CSTICK_DOWN, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTON(PAD_L, PAD_VALUE);
    MAP_BUTTON(PAD_A, PAD_HELD);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTONS(PAD_DOWN, PAD_VALUE, PAD_UP, PAD_VALUE, PAD_DIFFERENCE);
    MAP_BUTTON(PAD_L2, PAD_PRESSED);
    MAP_BUTTON(PAD_R2, PAD_PRESSED);
    MAP_BUTTON(PAD_A, PAD_HELD);
    MAP_BUTTON(PAD_X, PAD_HELD);
    MAP_BUTTON(PAD_B, PAD_HELD);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    MAP_BUTTON(PAD_R, PAD_HELD);
    MAP_BUTTON(PAD_A, PAD_VALUE);
    MAP_BUTTON(PAD_X, PAD_VALUE);
    MAP_BUTTON(PAD_B, PAD_VALUE);
    MAP_BUTTON(PAD_Y, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    // 113 to 115: turning the pages of past pitches; 116 and 117: pitching
    MAP_BUTTON(PAD_L3, PAD_RELEASED);
    MAP_BUTTON(PAD_L, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_R, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_STICK_PUSH, PAD_VALUE);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_L3, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    // 118: skips to the next pitch or scene
    MAP_BUTTON(PAD_Z, PAD_PRESSED);
    // 119 to 161
    MAP_BUTTON(PAD_R2, PAD_HELD);
    MAP_BUTTON(PAD_R2, PAD_RELEASED);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_UP, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_DOWN, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_LEFT, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_LEFT, PAD_RELEASED, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_RIGHT, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_RIGHT, PAD_RELEASED, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_L, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_L, PAD_RELEASED, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_R, PAD_FAST_REPEAT, PAD_BOTH);
    MAP_BUTTONS(PAD_R2, PAD_HELD, PAD_R, PAD_RELEASED, PAD_BOTH);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_HELD, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    // 162 to 178: pitching
    MAP_BUTTON(PAD_A, PAD_PRESSED);
    MAP_BUTTON(PAD_X, PAD_PRESSED);
    MAP_BUTTON(PAD_B, PAD_PRESSED);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTONS(PAD_R, PAD_PRESSED, PAD_L3, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_X, PAD_PRESSED, PAD_L, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_Y, PAD_PRESSED, PAD_L, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_B, PAD_PRESSED, PAD_L, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_A, PAD_PRESSED, PAD_L, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_R3, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_L, PAD_HELD, PAD_L3, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_L3, PAD_HELD, PAD_R3, PAD_VALUE, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_X, PAD_PRESSED, PAD_L2, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_Y, PAD_PRESSED, PAD_L2, PAD_HELD, PAD_BOTH);
    MAP_BUTTONS(PAD_B, PAD_PRESSED, PAD_L2, PAD_HELD, PAD_BOTH);
    // 179 to 187: batting
    MAP_BUTTON(PAD_STICK_PUSH, PAD_VALUE);
    MAP_BUTTON(PAD_A, PAD_RELEASED);
    MAP_BUTTONS(PAD_L2, PAD_HELD, PAD_STICK_LEFT, PAD_PRESSED, PAD_BOTH);
    MAP_BUTTONS(PAD_L2, PAD_HELD, PAD_STICK_RIGHT, PAD_PRESSED, PAD_BOTH);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTON(PAD_A, PAD_PRESSED);
    MAP_BUTTONS(PAD_R3, PAD_HELD, PAD_L3, PAD_READ_NONE, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTON(PAD_Y, PAD_PRESSED);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    // 188 to 199: fielding. 192 to 195 throw to a base
    MAP_BUTTON(PAD_STICK_PUSH, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_PUSH, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTON(PAD_X, PAD_VALUE);
    MAP_BUTTON(PAD_Y, PAD_VALUE);
    MAP_BUTTON(PAD_B, PAD_VALUE);
    MAP_BUTTON(PAD_A, PAD_VALUE);
    MAP_BUTTON(PAD_L, PAD_PRESSED);
    MAP_BUTTON(PAD_R2, PAD_VALUE);
    MAP_BUTTON(PAD_R2, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_PRESSED);
    // 200 to 215: running. 207 to 210 pick a base
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTON(PAD_CSTICK_PUSH, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_PUSH, PAD_VALUE);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTON(PAD_X, PAD_HELD);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    MAP_BUTTON(PAD_B, PAD_HELD);
    MAP_BUTTONS(PAD_RIGHT, PAD_HELD, PAD_L2, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_UP, PAD_HELD, PAD_L2, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_LEFT, PAD_HELD, PAD_L2, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTONS(PAD_DOWN, PAD_HELD, PAD_L2, PAD_HELD, PAD_FIRST_WITHOUT_SECOND);
    MAP_BUTTON(PAD_L, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTON(PAD_L2, PAD_HELD);
    MAP_BUTTON(PAD_R2, PAD_HELD);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    // 216 to 235: the replay menu
    MAP_BUTTON(PAD_CSTICK_X, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_Y, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_X, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_Y, PAD_VALUE);
    MAP_BUTTON(PAD_UP, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_DOWN, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_LEFT, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_RIGHT, PAD_FAST_REPEAT);
    MAP_BUTTON(PAD_L, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTON(PAD_A, PAD_HELD);
    MAP_BUTTON(PAD_X, PAD_HELD);
    MAP_BUTTON(PAD_B, PAD_HELD);
    MAP_BUTTON(PAD_Y, PAD_HELD);
    MAP_BUTTON(PAD_L2, PAD_HELD);
    MAP_BUTTON(PAD_R2, PAD_HELD);
    MAP_BUTTON(PAD_L3, PAD_HELD);
    MAP_BUTTON(PAD_R3, PAD_HELD);
    MAP_BUTTON(PAD_Z, PAD_HELD);
    MAP_BUTTON(PAD_START, PAD_HELD);
    // 236: off. 237 to 260: the buttons themselves, 236 plus their number. A console puts its own
    // axes here
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTON(PAD_START, PAD_VALUE);
    MAP_BUTTON(PAD_Z, PAD_VALUE);
    MAP_BUTTON(PAD_A, PAD_VALUE);
    MAP_BUTTON(PAD_X, PAD_VALUE);
    MAP_BUTTON(PAD_B, PAD_VALUE);
    MAP_BUTTON(PAD_Y, PAD_VALUE);
    MAP_BUTTON(PAD_L, PAD_VALUE);
    MAP_BUTTON(PAD_R, PAD_VALUE);
    MAP_BUTTON(PAD_L2, PAD_VALUE);
    MAP_BUTTON(PAD_R2, PAD_VALUE);
    MAP_BUTTON(PAD_L3, PAD_VALUE);
    MAP_BUTTON(PAD_R3, PAD_VALUE);
    MAP_BUTTON(PAD_UP, PAD_VALUE);
    MAP_BUTTON(PAD_DOWN, PAD_VALUE);
    MAP_BUTTON(PAD_LEFT, PAD_VALUE);
    MAP_BUTTON(PAD_RIGHT, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_RIGHT, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_LEFT, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_UP, PAD_VALUE);
    MAP_BUTTON(PAD_STICK_DOWN, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_RIGHT, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_LEFT, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_UP, PAD_VALUE);
    MAP_BUTTON(PAD_CSTICK_DOWN, PAD_VALUE);
    // 261 to 265: three buttons let go, between two that are off
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_L, PAD_RELEASED, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_UP, PAD_RELEASED, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DOWN, PAD_RELEASED, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);
    MAP_BUTTONS(PAD_DISABLED, PAD_READ_NONE, PAD_DISABLED, PAD_READ_NONE, PAD_FIRST_ONLY);

    SetConsoleMappings();
    mRecord.BindInput(this);
}

// Reset sampled edges, repeats and counters before a new input stream.
void cPadInput::ClearSampleState() {
    MEM_fill(mSampleState, 0, sizeof(mSampleState));
    mSampleFrame = 0;
    mUnk1554 = 0;
}

// How far a stick is pushed along one line: one side of it less the other.
float cPadInput::GetButtonDifference(int button, int opposite) {
    return GetAxis(GetButtonAxis(button)) - GetAxis(GetButtonAxis(opposite));
}

// Reads a button in one of the ways a control can ask for. A stick or the cross as a whole has no
// presses, only a push, an angle and its two lines.
float cPadInput::ReadButton(int button, int read) {
    float value = 0.0f;
    if (button != PAD_NONE) {
        if (button <= PAD_LAST_BUTTON) {
            switch (read) {
            case PAD_PRESSED:
                value = IsPressed(button);
                break;
            case PAD_RELEASED:
                value = IsReleased(button);
                break;
            case PAD_REPEAT:
                value = IsRepeated(button);
                break;
            case PAD_FAST_REPEAT:
                value = IsFastRepeated(button);
                break;
            case PAD_VALUE:
                value = GetAxis(button);
                break;
            case PAD_HELD:
            default:
                value = IsHeld(button);
                break;
            }
        } else if (read == PAD_VALUE) {
            float y = 0.0f;
            float x = 0.0f;
            switch (button) {
            case PAD_STICK_PUSH:
                y = GetButtonDifference(PAD_STICK_DOWN, PAD_STICK_UP);
                x = GetButtonDifference(PAD_STICK_RIGHT, PAD_STICK_LEFT);
                value = MIN(1.0f, Sqrt(y * y + x * x));
                break;
            case PAD_STICK_ANGLE:
                y = GetButtonDifference(PAD_STICK_DOWN, PAD_STICK_UP);
                x = GetButtonDifference(PAD_STICK_RIGHT, PAD_STICK_LEFT);
                value = atan2f(y, x);
                break;
            case PAD_STICK_Y:
                value = GetButtonDifference(PAD_STICK_DOWN, PAD_STICK_UP);
                break;
            case PAD_STICK_X:
                value = GetButtonDifference(PAD_STICK_RIGHT, PAD_STICK_LEFT);
                break;
            case PAD_CSTICK_PUSH:
                y = GetButtonDifference(PAD_CSTICK_DOWN, PAD_CSTICK_UP);
                x = GetButtonDifference(PAD_CSTICK_RIGHT, PAD_CSTICK_LEFT);
                value = MIN(1.0f, Sqrt(y * y + x * x));
                break;
            case PAD_CSTICK_ANGLE:
                y = GetButtonDifference(PAD_CSTICK_DOWN, PAD_CSTICK_UP);
                x = GetButtonDifference(PAD_CSTICK_RIGHT, PAD_CSTICK_LEFT);
                value = atan2f(y, x);
                break;
            case PAD_CSTICK_Y:
                value = GetButtonDifference(PAD_CSTICK_DOWN, PAD_CSTICK_UP);
                break;
            case PAD_CSTICK_X:
                value = GetButtonDifference(PAD_CSTICK_RIGHT, PAD_CSTICK_LEFT);
                break;
            case PAD_CROSS_PUSH:
                y = GetButtonDifference(PAD_DOWN, PAD_UP);
                x = GetButtonDifference(PAD_RIGHT, PAD_LEFT);
                value = MIN(1.0f, Sqrt(y * y + x * x));
                break;
            case PAD_CROSS_ANGLE:
                y = GetButtonDifference(PAD_DOWN, PAD_UP);
                x = GetButtonDifference(PAD_RIGHT, PAD_LEFT);
                value = atan2f(y, x);
                break;
            case PAD_CROSS_Y:
                value = GetButtonDifference(PAD_DOWN, PAD_UP);
                break;
            case PAD_CROSS_X:
                value = GetButtonDifference(PAD_RIGHT, PAD_LEFT);
                break;
            }
        }
    }
    return value;
}

// Reads a control of the game through its mapping.
float cPadInput::ReadControl(short control) {
    const cPadMapping& mapping = mMappings[control];
    short first = GetButtonAxis(mapping.mFirst);
    short second = GetButtonAxis(mapping.mSecond);
    return Combine(first, second, mapping.mCombine, mapping.mFirstRead, mapping.mSecondRead,
        mapping.mScale);
}

// Makes one value of two buttons. The answer to a question is 0 or 1.
float cPadInput::Combine(int first, int second, int combine, int firstRead, int secondRead,
    float scale) {
    float value = 0.0f;
    if (first != PAD_DISABLED) {
        float firstValue = ReadButton(first, firstRead);
        if (combine == PAD_FIRST_ONLY) {
            value = firstValue;
        } else {
            float secondValue = ReadButton(second, secondRead);
            switch (combine) {
            case PAD_FIRST_ONLY:
                break;
            case PAD_EITHER:
                value = firstValue != 0.0f || secondValue != 0.0f;
                break;
            case PAD_BOTH:
                value = firstValue != 0.0f && secondValue != 0.0f;
                break;
            case PAD_FIRST_WITHOUT_SECOND:
                value = secondValue == 0.0f && firstValue != 0.0f;
                break;
            case PAD_DIFFERENCE:
                value = firstValue - secondValue;
                break;
            case PAD_SECOND_WITH_FIRST:
                value = firstValue != 0.0f ? secondValue : 0.0f;
                break;
            case PAD_SECOND_WITHOUT_FIRST:
                value = firstValue != 0.0f ? 0.0f : secondValue;
                break;
            }
        }
    }
    return value * scale;
}

// The angle of the stick or the cross behind a control, in radians. A full turn says that the
// control has none.
float cPadInput::ReadControlAngle(short control) {
    float angle = kPadAngleNone;
    if (mMappings[control].mFirst != PAD_DISABLED) {
        switch (control) {
        case CONTROL_RIGHT_STICK:
        case CONTROL_RUNNER_SLIDE:
        case CONTROL_RUNNER_LEAD:
            angle = ReadButton(PAD_CSTICK_ANGLE, PAD_VALUE);
            break;
        case CONTROL_CROSS_X:
            angle = ReadButton(PAD_CROSS_ANGLE, PAD_VALUE);
            break;
        case CONTROL_CROSS_Y:
            angle = ReadButton(PAD_CROSS_ANGLE, PAD_VALUE);
            break;
        case CONTROL_FIELDER_RIGHT_STICK:
            angle = ReadButton(PAD_CSTICK_ANGLE, PAD_VALUE);
            break;
        case CONTROL_LEFT_STICK:
        case CONTROL_PITCH_AIM:
        case CONTROL_SWING_AIM:
        case CONTROL_FIELDER_MOVE:
            angle = ReadButton(PAD_STICK_ANGLE, PAD_VALUE);
            break;
        case CONTROL_DEBUG_CAMERA_TURN:
            angle = Combine(PAD_L, PAD_STICK_ANGLE, PAD_SECOND_WITHOUT_FIRST, PAD_HELD, PAD_VALUE, 1.0f);
            break;
        case CONTROL_DEBUG_CAMERA_MOVE:
            angle = Combine(PAD_L, PAD_CSTICK_ANGLE, PAD_SECOND_WITHOUT_FIRST, PAD_HELD, PAD_VALUE, 1.0f);
            break;
        default:
            angle = kPadAngleNone;
            break;
        }
    } else {
        angle = kPadAngleNone;
    }
    return angle;
}

// Start a fresh recording with room for the requested number of changes.
void cPadInput::StartRecording(int capacity) {
    ClearSampleState();
    mSampleFrame = 0;
    mRecord.BeginRecording(capacity);
}

// Playback starts with fresh sampled input and a frame count of zero.
void cPadInput::StartPlayback() {
    ClearSampleState();
    mSampleFrame = 0;
    mRecord.BeginPlayback();
}

// Playback takes its next sample from the recording instead of the hardware.
bool cPadInput::IsPlayingBack() const {
    return mRecord.mMode == cPadRecord::Playback;
}

// Persist the recorded changes before the next playback session.
void cPadInput::SaveRecording(const char* path) {
    mRecord.WriteFile(path);
}

// Load the recorded changes into the pad's existing playback storage.
void cPadInput::LoadRecording(const char* path) {
    mRecord.ReadFile(path);
}

// Updates the record, then samples each control's edges and repeat pulses.
void cPadInput::UpdateSamples() {
    bool keepEdges = true; // a press counts for all of its hold time; nothing turns this off
    mRecord.Update(++mSampleFrame);
    int edgeHold = mEdgeHoldFrames;
    for (int axis = GetAxisCount() - 1; axis >= 0; --axis) {
        if (mSampleState[axis].mStateAge < edgeHold) {
            if (!keepEdges) {
                mSampleState[axis].mPressed = 0;
                mSampleState[axis].mReleased = 0;
            }
            ++mSampleState[axis].mStateAge;
        } else {
            int held = GetAxis(axis) > 0.0f;
            if (held == mSampleState[axis].mHeld) {
                mSampleState[axis].mPressed = 0;
                mSampleState[axis].mReleased = 0;
            } else {
                mSampleState[axis].mHeld = held;
                if (held) {
                    mSampleState[axis].mPressed = 1;
                    mSampleState[axis].mReleased = 0;
                } else {
                    mSampleState[axis].mPressed = 0;
                    mSampleState[axis].mReleased = 1;
                }
                mSampleState[axis].mStateAge = 0;
            }
        }

        if (mSampleState[axis].mHeld) {
            if (!mSampleState[axis].mRepeatTimer) {
                mSampleState[axis].mRepeat = 1;
                mSampleState[axis].mRepeatTimer = mFirstRepeatDelay;
            } else if (--mSampleState[axis].mRepeatTimer <= 0) {
                mSampleState[axis].mRepeat = 1;
                mSampleState[axis].mRepeatTimer = mRepeatInterval;
            } else {
                mSampleState[axis].mRepeat = 0;
            }
            if (!mSampleState[axis].mAcceleratedTimer) {
                mSampleState[axis].mAcceleratedRepeat = 1;
                mSampleState[axis].mAcceleratedTimer = mFirstRepeatDelay;
                mSampleState[axis].mRepeatCount = 1;
            } else if (--mSampleState[axis].mAcceleratedTimer <= 0) {
                mSampleState[axis].mAcceleratedRepeat = 1;
                ++mSampleState[axis].mRepeatCount;
                mSampleState[axis].mAcceleratedTimer =
                    mSampleState[axis].mRepeatCount >= mAccelerateAfterCount
                        ? mFastRepeatInterval
                        : mRepeatInterval;
            } else {
                mSampleState[axis].mAcceleratedRepeat = 0;
            }
        } else {
            mSampleState[axis].mRepeat = 0;
            mSampleState[axis].mRepeatTimer = 0;
            mSampleState[axis].mAcceleratedRepeat = 0;
            mSampleState[axis].mAcceleratedTimer = 0;
            mSampleState[axis].mRepeatCount = 0;
        }
        if (mSampleState[axis].mRepeat && mSampleState[axis].mRepeatTimer <= edgeHold) {
            mSampleState[axis].mRepeatTimer = edgeHold + 1;
        }
        if (mSampleState[axis].mAcceleratedRepeat && mSampleState[axis].mAcceleratedTimer <= edgeHold) {
            mSampleState[axis].mAcceleratedTimer = edgeHold + 1;
        }
    }
}

// Advance the sample clock without delivering a new edge or repeat.
void cPadInput::AdvanceWithoutInput() {
    mControlGroup = -1;
    ++mSampleFrame;
    for (int axis = GetAxisCount() - 1; axis >= 0; --axis) {
        mSampleState[axis].mPressed = 0;
        mSampleState[axis].mReleased = 0;
        mSampleState[axis].mRepeat = 0;
        mSampleState[axis].mAcceleratedRepeat = 0;
    }
}

// Forgets the last control read and all samples.
void cPadInput::ResetSamples() {
    mControlGroup = -1;
    MEM_fill(mSampleState, 0, sizeof(mSampleState));
    mSampleFrame = 0;
    mUnk1554 = 0;
}

// Returns the raw word read by the pad backend query.
unsigned int ReadPadBackendWord() {
    return cPadInput::sBackendWord;
}

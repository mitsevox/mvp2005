// padinput.h: cPadInput, one controller, and the mappings from the game's controls to its buttons.
// Names are ours (evidence.tsv).
#ifndef PADINPUT_H
#define PADINPUT_H

#include "common/input/controllers.h"
#include "common/input/padrecord.h"

// What a button did in the last sample, and its repeats while it is held.
struct PadSampleState {
    int mPressed;
    int mReleased;
    int mHeld;
    int mRepeat;
    int mRepeatTimer;
    int mAcceleratedRepeat;
    int mRepeatCount;
    int mAcceleratedTimer;
    unsigned char mStateAge;
    unsigned char mPad21[3]; // Remaining per-control bytes are unresolved.
};

// The buttons that a control can be mapped to. The names are those of the GameCube's pad.
enum ePadButton {
    PAD_DISABLED = -2, // the control does nothing on this console
    PAD_NONE = -1,
    PAD_ANY = 0,
    PAD_START = 1,
    PAD_Z = 2,
    PAD_A = 3,
    PAD_X = 4,
    PAD_B = 5,
    PAD_Y = 6,
    PAD_L = 7,
    PAD_R = 8,
    // Only pads with more buttons than this one have these. Mapped alone, they do nothing here.
    PAD_L2 = 9,
    PAD_R2 = 10,
    PAD_L3 = 11,
    PAD_R3 = 12,
    PAD_UP = 13,
    PAD_DOWN = 14,
    PAD_LEFT = 15,
    PAD_RIGHT = 16,
    PAD_STICK_RIGHT = 17,
    PAD_STICK_LEFT = 18,
    PAD_STICK_UP = 19,
    PAD_STICK_DOWN = 20,
    PAD_CSTICK_RIGHT = 21,
    PAD_CSTICK_LEFT = 22,
    PAD_CSTICK_UP = 23,
    PAD_CSTICK_DOWN = 24,
    NUM_PAD_BUTTONS = 24,

    PAD_LAST_BUTTON = 180,

    // Worked out from the four sides of a stick or of the cross: how far it is pushed, which way, and
    // its two lines, down and right above zero.
    PAD_STICK_PUSH = 181,
    PAD_STICK_ANGLE = 182,
    PAD_STICK_Y = 183,
    PAD_STICK_X = 184,
    PAD_CSTICK_PUSH = 185,
    PAD_CSTICK_ANGLE = 186,
    PAD_CSTICK_Y = 187,
    PAD_CSTICK_X = 188,
    PAD_CROSS_PUSH = 189,
    PAD_CROSS_ANGLE = 190,
    PAD_CROSS_Y = 191,
    PAD_CROSS_X = 192
};

// What about a button a control reads.
enum ePadRead {
    PAD_READ_NONE = -1,
    PAD_PRESSED = 0,
    PAD_RELEASED = 1,
    PAD_HELD = 2,
    PAD_REPEAT = 3,
    PAD_FAST_REPEAT = 4,
    PAD_VALUE = 5
};

// How the two buttons of a control make one value.
enum ePadCombine {
    PAD_FIRST_ONLY = -1,
    PAD_EITHER = 0,
    PAD_BOTH = 1,
    PAD_FIRST_WITHOUT_SECOND = 2,
    PAD_DIFFERENCE = 3,
    PAD_SECOND_WITH_FIRST = 4,   // the second's value while the first is down
    PAD_SECOND_WITHOUT_FIRST = 5
};

// The buttons behind one control of the game.
struct cPadMapping {
    cPadMapping()
    {
        mFirst = PAD_NONE;
        mSecond = PAD_NONE;
        mFirstRead = PAD_READ_NONE;
        mSecondRead = PAD_READ_NONE;
        mCombine = PAD_FIRST_ONLY;
        mScale = 1.0f;
    }
    cPadMapping(short first, short firstRead, short second = PAD_NONE, short secondRead = PAD_READ_NONE,
        short combine = PAD_FIRST_ONLY, float scale = 1.0f)
    {
        mFirst = first;
        mSecond = second;
        mFirstRead = firstRead;
        mSecondRead = secondRead;
        mCombine = combine;
        mScale = scale;
    }

    short mFirst;
    short mSecond;
    short mFirstRead;
    short mSecondRead;
    short mCombine;
    float mScale;
};

// One controller, whatever its make.
class cPadInput {
public:
    // The entries of the mapping table: the game's controls, then the pad's buttons.
    enum { NUM_CONTROLS = 236, NUM_MAPPINGS = 267, NUM_SAMPLED_BUTTONS = 32 };

    virtual ~cPadInput() {}
    virtual void ClearSampleState();
    virtual void BeginHardwareSample() {}
    virtual void FinishHardwareSample() {}
    // Asks the hardware again; IsConnected tells what the last sample found.
    virtual int CheckConnection() { return IsConnected(); }
    virtual int IsConnected() = 0;
    virtual int GetAxisCount() = 0;
    virtual float GetAxis(int axis) = 0;
    virtual void SetAxis(int axis, float value) = 0;
    virtual const char* GetBackendName() = 0;
    virtual int UnusedQuery1() = 0;
    virtual int UnusedQuery2() { return -1; }
    virtual void UnusedAction1() {}
    virtual int UnusedQuery3() { return 0; }
    virtual int UnusedQuery4() { return 0; }
    virtual int UnusedQuery5() { return 0; }
    virtual void UnusedAction2() {}
    // The direction the camera looks, for a stick that moves a player on the screen.
    virtual float GetViewHeading() = 0;
    virtual void SetViewHeading(float heading) = 0;
    virtual unsigned int GetBackendWord() { return ReadPadBackendWord(); }
    virtual int HasRumble() { return 0; }
    virtual void StartStrongRumble(float strength, int frames) {}
    virtual void StartLightRumble(float strength, int frames) {}
    virtual void EnableRumble(int enabled) {}
    // The sampled axis behind a button of the pad.
    virtual int GetButtonAxis(int button) { return button; }
    virtual const char* UnusedText1() { return ""; }
    virtual const char* UnusedText2() { return ""; }
    virtual int UnusedQuery6() { return 0; }
    virtual int UnusedQuery7() { return 0; }
    virtual int UnusedQuery8() { return 0; }
    virtual int UnusedQuery9() { return 0; }
    virtual int UnusedQuery10() { return 0; }
    virtual int UnusedQuery11() { return 0; }
    virtual int UnusedQuery12() { return 0; }
    virtual int UnusedQuery13() { return 0; }
    virtual void UnusedAction3() {}
    virtual void UnusedAction4() {}
    virtual int UnusedQuery14() { return 0; }
    // Changes the mappings that this console has its own buttons for.
    virtual void SetConsoleMappings() {}
    virtual void UnusedAction5(float) {}
    // The sampled state, to keep it and to put it back.
    virtual int GetStateSize() = 0;
    virtual void SampleState(void* state) = 0;
    virtual void SetState(const void* state) = 0;
    virtual void ForwardSampleState(void* state) { SampleState(state); }
    virtual void ForwardSetState(const void* state) { SetState(state); }
    virtual int ForwardGetStateSize() { return GetStateSize(); }
    virtual int UnusedQuery15() { return 0; }
    virtual int UnusedQuery16() { return 0; }

    void Initialize();
    float ReadControl(short control);
    float ReadControlAngle(short control);

    void StartRecording(int capacity);
    void StartPlayback();
    bool IsPlayingBack() const;
    void SaveRecording(const char* path);
    void LoadRecording(const char* path);
    void UpdateSamples();
    void AdvanceWithoutInput();
    void ResetSamples();

private:
    bool IsSampled(int button) const { return button >= 0 && button < NUM_SAMPLED_BUTTONS; }
    bool IsPressed(int button) const { return IsSampled(button) && mSampleState[button].mPressed; }
    bool IsReleased(int button) const { return IsSampled(button) && mSampleState[button].mReleased; }
    bool IsHeld(int button) const { return IsSampled(button) && mSampleState[button].mHeld; }
    bool IsRepeated(int button) const { return IsSampled(button) && mSampleState[button].mRepeat; }
    bool IsFastRepeated(int button) const
    {
        return IsSampled(button) && mSampleState[button].mAcceleratedRepeat;
    }
    float GetButtonDifference(int button, int opposite);
    float ReadButton(int button, int read);
    float Combine(int first, int second, int combine, int firstRead, int secondRead, float scale);

public:

    cPadMapping mMappings[NUM_MAPPINGS];
    int mUnk10B0;
    int mConnectionCheckDisabled;
    int mControlGroup; // what the last control read belongs to; nothing reads it
    PadSampleState mSampleState[NUM_SAMPLED_BUTTONS];
    int mEdgeHoldFrames;
    int mFirstRepeatDelay;
    int mRepeatInterval;
    int mAccelerateAfterCount;
    int mFastRepeatInterval;
    int mSampleFrame;
    int mUnk1554;
    cPadRecord mRecord;

    static unsigned int sBackendWord; // Nothing sets it.
};

#endif

#ifndef UNK_PADRECORD_H
#define UNK_PADRECORD_H

class cPadInput;

// Carries a sample timestamp through the pad recorder's decimal integer file format.
union PadRecordTime {
    int word;
    float value;
};

// One captured change in a pad channel.
struct PadRecordChange {
    int mFrame;
    short mChannel;
    short mValue;
    float mTime;
};

// A channel's most recent recorded value and frame.
struct PadRecordChannel {
    short mValue;
    unsigned char mPad02[2]; // No recovered reader uses these bytes.
    int mFrame;
};

// In progress. Captures and plays back changes in the sampled pad state.
class cPadRecord {
public:
    enum Mode { Idle, Recording, Playback };

    cPadRecord();
    ~cPadRecord();
    void BindInput(cPadInput* input);
    int BeginRecording(int capacity);
    int WriteFile(const char* path);
    int ReadFile(const char* path);
    void Update(int frame);

    Mode mMode;
    cPadInput* mInput;
    int mUnk08;
    PadRecordChannel* mChannels;
    PadRecordChange* mChanges;
    int mCapacity;
    int mChangeCount;
    int mPlaybackIndex;
    float mSampleTime;
};

// In progress. A sampled control's edge and repeat state.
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

    // Worked out from the four sides of a stick or of the cross.
    PAD_STICK_PUSH = 181,  // how far the stick is pushed
    PAD_CSTICK_PUSH = 185,
    PAD_CROSS_PUSH = 189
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

unsigned int ReadPadBackendWord();

// In progress. Common pad sampling and capture state, before any hardware-private members.
class cPadInput {
public:
    // The entries of the mapping table: the game's controls, then the pad's buttons.
    enum { NUM_CONTROLS = 236, NUM_MAPPINGS = 267 };

    virtual ~cPadInput() {}
    virtual void ClearSampleState();
    virtual void BeginHardwareSample();
    virtual void FinishHardwareSample();
    virtual int CheckConnection();
    virtual int IsConnected() = 0;
    virtual int GetAxisCount() = 0;
    virtual float GetAxis(int axis) = 0;
    virtual void SetAxis(int axis, float value) = 0;
    virtual const char* GetBackendName() = 0;
    virtual int Slot11() = 0;
    virtual int Slot12() { return -1; }
    virtual void Slot13() {}
    virtual int Slot14() { return 0; }
    virtual int Slot15() { return 0; }
    virtual int Slot16() { return 0; }
    virtual void Slot17() {}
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
    virtual const char* Slot26() { return ""; }
    virtual const char* Slot27() { return ""; }
    virtual int Slot28() { return 0; }
    virtual int Slot29() { return 0; }
    virtual int Slot30() { return 0; }
    virtual int Slot31() { return 0; }
    virtual int Slot32() { return 0; }
    virtual int Slot33() { return 0; }
    virtual int Slot34() { return 0; }
    virtual int Slot35() { return 0; }
    virtual void Slot36() {}
    virtual void Slot37() {}
    virtual int Slot38() { return 0; }
    // Changes the mappings that this console has its own buttons for.
    virtual void SetConsoleMappings() {}
    virtual void Slot40(float) {}
    // The sampled state, to keep it and to put it back.
    virtual int GetStateSize() = 0;
    virtual void SampleState(void* state) = 0;
    virtual void SetState(const void* state) = 0;
    virtual void Slot44(void* state) { SampleState(state); }
    virtual void Slot45(const void* state) { SetState(state); }
    virtual int Slot46() { return GetStateSize(); }
    virtual int Slot47() { return 0; }
    virtual int Slot48() { return 0; }

    void StartRecording(int capacity);
    void StartPlayback();
    bool IsPlayingBack() const;
    void SaveRecording(const char* path);
    void LoadRecording(const char* path);
    void UpdateSamples();
    void AdvanceWithoutInput();
    void ResetSamples();

    cPadMapping mMappings[NUM_MAPPINGS];
    int mUnk10B0;
    int mConnectionCheckDisabled;
    int mUnk10B8;
    PadSampleState mSampleState[32];
    int mEdgeHoldFrames;
    int mFirstRepeatDelay;
    int mRepeatInterval;
    int mAccelerateAfterCount;
    int mFastRepeatInterval;
    int mSampleFrame;
    int mUnk1554;
    cPadRecord mRecord;
};

extern "C" {
float fn_802DC1D8(cPadInput* input, short control);
float fn_802DC3E8(cPadInput* input, short control);
}

#endif

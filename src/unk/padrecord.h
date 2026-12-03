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
    unsigned char mPad08[4]; // Held-state storage is unresolved in this reconstruction.
    int mRepeat;
    unsigned char mPad10[4]; // Repeat timing storage is unresolved in this reconstruction.
    int mAcceleratedRepeat;
    unsigned char mPad18[0xC]; // The rest of the per-control sample is unresolved.
};

// In progress. Common pad sampling and capture state, before any hardware-private members.
class cPadInput {
public:
    virtual ~cPadInput();
    virtual void ClearSampleState();
    virtual void BeginHardwareSample();
    virtual void FinishHardwareSample();
    virtual int CheckConnection();
    virtual int IsConnected() = 0;
    virtual int GetAxisCount() = 0;
    virtual float GetAxis(int axis) = 0;
    virtual void SetAxis(int axis, float value) = 0;
    virtual const char* GetBackendName() = 0;

    void StartRecording(int capacity);
    void StartPlayback();
    bool IsPlayingBack() const;
    void SaveRecording(const char* path);
    void LoadRecording(const char* path);
    void AdvanceWithoutInput();
    void ResetSamples();

    unsigned char mPad00[0x10B4]; // Mapping tables and state before the connection gate remain unresolved.
    int mConnectionCheckDisabled;
    int mUnk10B8;
    PadSampleState mSampleState[32];
    unsigned char mPad153C[0x14]; // Other sampling settings before the frame counter remain unresolved.
    int mSampleFrame;
    int mUnk1554;
    cPadRecord mRecord;
};

extern "C" {
float fn_802DC1D8(cPadInput* input, short control);
float fn_802DC3E8(cPadInput* input, short control);
}

#endif

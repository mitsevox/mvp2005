// padrecord.h: cPadRecord, a recording of a controller: each change of an axis with its frame.
// Names are ours (evidence.tsv).
#ifndef PADRECORD_H
#define PADRECORD_H

class cPadInput;

// The file has every number as a decimal integer, a float too: its bits.
union PadRecordFloat {
    int word;
    float value;
};

// One change of an axis.
struct PadRecordChange {
    int mFrame;
    short mChannel;     // the axis
    short mValue;       // 0 to 255
    float mViewHeading; // the way the camera looked, which a stick's direction depends on
};

// The last value recorded for an axis.
struct PadRecordChannel {
    short mValue;
    int mFrame;
};

class cPadRecord {
public:
    enum Mode { Idle, Recording, Playback };

    cPadRecord();
    ~cPadRecord();
    void BindInput(cPadInput* input);
    int BeginRecording(int capacity);
    int BeginPlayback();
    int WriteFile(const char* path);
    int ReadFile(const char* path);
    void Update(int frame);
    void Record(int frame);
    void PlayBack(int frame);

    Mode mMode;
    cPadInput* mInput;
    int mUnk08; // changes recorded since the start; nothing reads it
    PadRecordChannel* mChannels;
    PadRecordChange* mChanges;
    int mCapacity;
    int mChangeCount;
    int mPlaybackIndex;
    float mViewHeading;
};

#endif

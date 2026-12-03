#include "padrecord.h"

#include "gamelib/gamelib.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"

#include <stdio.h>
#include <string.h>

extern "C" int fn_802DCB5C(cPadRecord* record);
extern "C" int fn_802DCCCC(HANDLE_def* handle, int* offset, int* value);
extern "C" void fn_802DCEC4(cPadRecord* record, int frame);
extern "C" void fn_802DD0BC(cPadRecord* record, int frame);

// Reset sampled edges, repeats and counters before a new input stream.
void cPadInput::ClearSampleState() {
    MEM_fill(mSampleState, 0, sizeof(mSampleState));
    mSampleFrame = 0;
    mUnk1554 = 0;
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
    fn_802DCB5C(&mRecord);
}

// Persist the recorded changes before the next playback session.
void cPadInput::SaveRecording(const char* path) {
    mRecord.WriteFile(path);
}

// Load the recorded changes into the pad's existing playback storage.
void cPadInput::LoadRecording(const char* path) {
    mRecord.ReadFile(path);
}

// Advance the sample clock without delivering a new edge or repeat.
void cPadInput::AdvanceWithoutInput() {
    mUnk10B8 = -1;
    ++mSampleFrame;
    for (int axis = GetAxisCount() - 1; axis >= 0; --axis) {
        mSampleState[axis].mPressed = 0;
        mSampleState[axis].mReleased = 0;
        mSampleState[axis].mRepeat = 0;
        mSampleState[axis].mAcceleratedRepeat = 0;
    }
}

// Invalidate the selected mapping and discard all prior samples.
void cPadInput::ResetSamples() {
    mUnk10B8 = -1;
    MEM_fill(mSampleState, 0, sizeof(mSampleState));
    mSampleFrame = 0;
    mUnk1554 = 0;
}

// A recorder has no pad or capture storage until it is bound and started.
cPadRecord::cPadRecord()
    : mMode(Idle), mInput(0), mUnk08(0), mChannels(0), mChanges(0), mCapacity(0), mChangeCount(0), mPlaybackIndex(0) {
}

// Release both owned recording buffers.
cPadRecord::~cPadRecord() {
    if (mChannels) {
        ::operator delete(mChannels);
        mChannels = 0;
    }
    if (mChanges) {
        ::operator delete(mChanges);
        mChanges = 0;
    }
}

// Route sampling and playback through the pad that owns this recorder.
void cPadRecord::BindInput(cPadInput* input) {
    mInput = input;
}

// Allocate per-axis history once and resize the change log when its capacity changes.
int cPadRecord::BeginRecording(int capacity) {
    if (!mChannels) {
        PadRecordChannel* channels = new (0) PadRecordChannel[mInput->GetAxisCount()];
        mChannels = channels;
        MEM_fill(channels, 0, mInput->GetAxisCount() * sizeof(PadRecordChannel));
    }
    mChangeCount = 0;
    if (capacity != mCapacity) {
        if (mChanges) {
            ::operator delete(mChanges);
            mChanges = 0;
        }
        mCapacity = capacity;
        mChanges = new (0) PadRecordChange[capacity];
    }
    int started;
    if (!mChanges) {
        started = 0;
    } else {
        mMode = Recording;
        started = 1;
    }
    return started;
}

// Store a change count followed by frame, channel, value and timestamp for each change.
int cPadRecord::WriteFile(const char* path) {
    HANDLE_def* handle;
    char line[256];
    const int priority = 100;
    FILESYS_opensync(path, 6, priority, &handle);
    if (handle) {
        sprintf(line, "%d\n", mChangeCount);
        int offset = FILESYS_writesync(handle, 0, line, strlen(line), priority);
        for (int i = 0; i < mChangeCount; ++i) {
            const PadRecordChange& change = mChanges[i];
            PadRecordTime time;
            time.value = change.mTime;
            sprintf(line, "%d %d %d %d\n", change.mFrame, change.mChannel, change.mValue, time.word);
            offset += FILESYS_writesync(handle, offset, line, strlen(line), priority);
        }
        FILESYS_closesync(handle, priority);
    }
    return 1;
}

// Restore the saved changes and their timestamp bit patterns from a recording file.
int cPadRecord::ReadFile(const char* path) {
    HANDLE_def* handle;
    const int priority = 100;
    FILESYS_opensync(path, 1, priority, &handle);
    if (handle) {
        int offset = 0;
        int changeCount;
        fn_802DCCCC(handle, &offset, &changeCount);
        mChangeCount = changeCount;
        for (int i = 0; i < mChangeCount; ++i) {
            int frame;
            int channel;
            int sample;
            PadRecordTime time;
            fn_802DCCCC(handle, &offset, &frame);
            fn_802DCCCC(handle, &offset, &channel);
            fn_802DCCCC(handle, &offset, &sample);
            fn_802DCCCC(handle, &offset, &time.word);
            mChanges[i].mFrame = frame;
            mChanges[i].mChannel = channel;
            mChanges[i].mValue = sample;
            mChanges[i].mTime = time.value;
        }
        FILESYS_closesync(handle, priority);
    }
    return 1;
}

// Each frame goes to either the recorder or the playback reader.
void cPadRecord::Update(int frame) {
    switch (mMode) {
    case Recording:
        fn_802DCEC4(this, frame);
        break;
    case Playback:
        fn_802DD0BC(this, frame);
        break;
    case Idle:
    default:
        break;
    }
}

// The default connection check reports the hardware pad's current state.
int cPadInput::CheckConnection() {
    return IsConnected();
}

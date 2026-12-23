// padrecord.cpp: cPadRecord, which records what a controller does and plays it back. The file name
// is ours (docs/filemap.md).
#include "common/input/padrecord.h"
#include "common/input/padinput.h"
#include "gamelib/gamelib.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

// Goes back to the first change and keeps the way the camera looks now until a change brings another.
int cPadRecord::BeginPlayback() {
    mMode = Playback;
    mPlaybackIndex = 0;
    mViewHeading = mInput->GetViewHeading();
    return 1;
}

// Writes the number of changes, then for each change its frame, axis, value and the way the camera
// looked, that one as the bits of its float.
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
            PadRecordFloat heading;
            heading.value = change.mViewHeading;
            sprintf(line, "%d %d %d %d\n", change.mFrame, change.mChannel, change.mValue, heading.word);
            offset += FILESYS_writesync(handle, offset, line, strlen(line), priority);
        }
        FILESYS_closesync(handle, priority);
    }
    return 1;
}

// A recorded decimal field ends with a space or newline within its read window.
int ReadPadRecordingInteger(HANDLE_def* handle, int* offset, int* value)
{
    char token[20];
    FILESYS_readsync(handle, *offset, token, sizeof(token), 100);
    int size;
    for (size = 0; token[size] != '\n' && token[size] != ' '; size++) {
    }
    token[size] = '\0';
    *offset = *offset + size + 1;
    *value = atoi(token);
    return 1;
}

// Reads back what WriteFile wrote. It does not make room: the recording has to be started first.
int cPadRecord::ReadFile(const char* path) {
    HANDLE_def* handle;
    const int priority = 100;
    FILESYS_opensync(path, 1, priority, &handle);
    if (handle) {
        int offset = 0;
        int changeCount;
        ReadPadRecordingInteger(handle, &offset, &changeCount);
        mChangeCount = changeCount;
        for (int i = 0; i < mChangeCount; ++i) {
            int frame;
            int channel;
            int sample;
            PadRecordFloat heading;
            ReadPadRecordingInteger(handle, &offset, &frame);
            ReadPadRecordingInteger(handle, &offset, &channel);
            ReadPadRecordingInteger(handle, &offset, &sample);
            ReadPadRecordingInteger(handle, &offset, &heading.word);
            mChanges[i].mFrame = frame;
            mChanges[i].mChannel = channel;
            mChanges[i].mValue = sample;
            mChanges[i].mViewHeading = heading.value;
        }
        FILESYS_closesync(handle, priority);
    }
    return 1;
}

// Each frame goes to either the recorder or the playback reader.
void cPadRecord::Update(int frame) {
    switch (mMode) {
    case Recording:
        Record(frame);
        break;
    case Playback:
        PlayBack(frame);
        break;
    case Idle:
    default:
        break;
    }
}

// Writes down each axis that has another value than before. The pad gets the rounded values back, so
// the game sees now what it will see in the playback.
void cPadRecord::Record(int frame) {
    mInput->SetViewHeading(mViewHeading);
    for (int channel = 0; channel < mInput->GetAxisCount(); ++channel) {
        float value = mInput->GetAxis(channel);
        float scaled = value * 255.0f + 0.5f;
        short sample = (short)scaled;
        float rounded = sample * (1.0f / 255.0f);
        mInput->SetAxis(channel, rounded);
        if (sample != mChannels[channel].mValue) {
            mUnk08++;
            mChanges[mChangeCount].mFrame = frame;
            mChanges[mChangeCount].mChannel = channel;
            mChanges[mChangeCount].mValue = sample;
            mChanges[mChangeCount].mViewHeading = mInput->GetViewHeading();
            mViewHeading = mInput->GetViewHeading();
            mChangeCount++;
            mChannels[channel].mValue = sample;
            mChannels[channel].mFrame = frame;
        }
    }
}

// Gives the pad the changes of a frame.
void cPadRecord::PlayBack(int frame) {
    if (mPlaybackIndex != mChangeCount) {
        mInput->SetViewHeading(mViewHeading);
        while (mChanges[mPlaybackIndex].mFrame < frame)
            mPlaybackIndex++;
        while (mChanges[mPlaybackIndex].mFrame == frame) {
            float value = mChanges[mPlaybackIndex].mValue * (1.0f / 255.0f);
            mInput->SetAxis(mChanges[mPlaybackIndex].mChannel, value);
            mInput->SetViewHeading(mChanges[mPlaybackIndex].mViewHeading);
            mViewHeading = mChanges[mPlaybackIndex].mViewHeading;
            mPlaybackIndex++;
        }
    }
}

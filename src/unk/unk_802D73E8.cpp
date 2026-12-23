// Controller routing and pad sample recording share this retail input object.
// Its original source path remains unknown.
#include "padinputmanager.h"
#include "gc/nativepad.h"
#include "math.h"
#include "gamelib/gamelib.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/synctask.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern cPadInputManager* lbl_8061EDF8;
extern int lbl_8061EDFC;
extern int lbl_8061EE00;
extern float lbl_8061EE04;
extern int lbl_8061EE0C;
extern int lbl_8061EE10;
extern int lbl_8061EE1C;
extern int lbl_8061EE24[];
extern int lbl_8061F24C[];
extern int gUseRadialDeadZone;
extern cPadInput* lbl_8068DF34;

extern "C" int fn_802D78D8(int checkMode);

int GetControllerDeviceCount();
cPadInput* GetControllerDevice(int slot);
float ReadMappedControllerValue(int slot, int control);
float ReadMappedControllerAngle(int slot, int control);

// Shuts down controller devices before releasing the input manager.
cControllerSystem::~cControllerSystem() {
    lbl_8061EDF8->ShutdownDevices();
    delete lbl_8061EDF8;
    lbl_8061EDF8 = 0;
}

// Advances the registered devices without new hardware input.
void AdvanceControllerSamplesWithoutInput() {
    lbl_8061EDF8->AdvanceSamplesWithoutInput();
}

// Clears device samples and resets the controller update count.
void ClearControllerSamples() {
    lbl_8061EDF8->ClearSamples(-1, -1);
    lbl_8061EE1C = 0;
}

// Begins a hardware sample once the controller manager has been initialized.
void BeginControllerSample() {
    if (lbl_8061EE10) {
        lbl_8061EDF8->BeginDeviceSamples();
    }
}

// Services the task queue and sampling while controller connections settle.
void WaitForControllerSample() {
    unsigned int start = TIMER_getticks();
    unsigned int lastTick = start;
    do {
        unsigned int tick = TIMER_getticks();
        if (tick != lastTick) {
            SYNCTASK_run(0);
            lbl_8061EDF8->Slot8(-1, -1);
            lbl_8061EDF8->ReadDeviceSamples(1);
        }
        lastTick = tick;
    } while (lastTick - start <= 4);
}

// Checks again after allowing the hardware state to settle, returning -1 when no slot qualifies.
int ConfirmDisconnectedController(int checkMode) {
    int slot;
    if (fn_802D78D8(checkMode) == -1) {
        slot = -1;
    } else {
        WaitForControllerSample();
        slot = fn_802D78D8(checkMode);
    }
    return slot;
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
    return lbl_8061EDF8->QueryStatus(status);
}

// Maps a logical slot to its device slot. This build uses the same numbering for both.
int MapControllerSlot(int slot) {
    return slot;
}

// Allows controller rumble requests to reach the active devices.
void EnableControllerRumble() {
    lbl_8061EE0C = 1;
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
int CheckControllerAvailable(int slot, int checkMode) {
    int available = 0;
    if (slot != -1) {
        cPadInput* pad = GetControllerDevice(MapControllerSlot(slot));
        if (pad->mConnectionCheckDisabled == 0) {
            if (checkMode) {
                available = pad->CheckConnection();
            } else {
                available = pad->IsConnected();
            }
        }
    }
    return available;
}

// Tests a nonzero enabled control value. A slot of -1 has no input.
int IsControllerControlActive(int slot, int control) {
    if (slot != -1) {
        int mask = lbl_8061EE24[control];
        if ((lbl_8061EDFC & mask) || mask == -1) {
            float input = ReadMappedControllerValue(slot, control);
            return input != 0.0f;
        }
    }
    return 0;
}

// Reads an enabled analog control. An unavailable control gives a neutral value of zero.
extern "C" float ReadControllerValue(int slot, int control) {
    if (slot != -1) {
        int mask = lbl_8061EE24[control];
        if ((lbl_8061EDFC & mask) || mask == -1) {
            return ReadMappedControllerValue(slot, control);
        }
    }
    return 0.0f;
}

// Reads an enabled control angle in radians. A full turn marks an unavailable angle.
float ReadControllerAngle(int slot, int control) {
    if (slot != -1) {
        int mask = lbl_8061EE24[control];
        if ((lbl_8061EDFC & mask) || mask == -1) {
            return ReadMappedControllerAngle(slot, control);
        }
    }
    return 2.0f * M_PI;
}

// Returns the cached view heading for the next hardware sample.
float GetControllerViewHeading() {
    return lbl_8061EE04;
}

// Returns the number of occupied device slots, including any device awaiting a connection.
int GetControllerDeviceCount() {
    return lbl_8061EDF8->CountDevices();
}

// Returns the device registered in a controller slot.
cPadInput* GetControllerDevice(int slot) {
    return lbl_8061EDF8->GetDevice(slot);
}

// Selects the mapping for a control before reading its analog value.
float ReadMappedControllerValue(int slot, int control) {
    float value = 0.0f;
    if (slot != -1) {
        slot = MapControllerSlot(slot);
        cPadInput* pad = lbl_8061EDF8->mDevices[slot];
        pad->mUnk10B8 = lbl_8061F24C[control];
        value = fn_802DC1D8(pad, control);
    }
    return value;
}

// Selects the mapping for a control before reading its angle in radians.
float ReadMappedControllerAngle(int slot, int control) {
    float angle = 2.0f * M_PI;
    if (slot != -1) {
        slot = MapControllerSlot(slot);
        cPadInput* pad = lbl_8061EDF8->mDevices[slot];
        pad->mUnk10B8 = lbl_8061F24C[control];
        angle = fn_802DC3E8(pad, control);
    }
    return angle;
}

// Queues a control mask and suppresses the current mask until the next update.
void QueueControllerControlMask(int mask) {
    if ((lbl_8061EDFC == 0 || lbl_8061EE00 == lbl_8061EDFC) && lbl_8061EDFC != mask) {
        lbl_8061EDFC = 0;
        lbl_8061EE00 = mask;
    }
}

// Releases every hardware slot before platform teardown.
void cPadInputManager::ShutdownDevices() {
    for (int slot = 0; slot < 4; ++slot) {
        ReleaseDevice(slot);
    }
    ShutdownNativePadBackend();
}

// Clears the slot before destroying its pad and sample storage.
void cPadInputManager::ReleaseDevice(int slot) {
    cPadInput* device = mDevices[slot];
    mDevices[slot] = 0;
    char* samples = mCaptureBuffers[slot];
    mCaptureBuffers[slot] = 0;
    delete device;
    delete[] samples;
}

// Counts devices registered in the four hardware slots.
int cPadInputManager::CountDevices() {
    int count = 0;
    for (int slot = 0; slot < 4; slot++) {
        if (mDevices[slot]) {
            count++;
        }
    }
    return count;
}

// Resolves a slot to its registered device, or null if it has none.
cPadInput* cPadInputManager::GetDevice(int slot) {
    return mDevices[slot];
}

// Begins hardware sampling on registered devices and publishes the current device.
void cPadInputManager::BeginDeviceSamples() {
    for (int slot = 0; slot < 4; slot++) {
        lbl_8068DF34 = mDevices[slot];
        if (lbl_8068DF34) {
            lbl_8068DF34->BeginHardwareSample();
        }
    }
}

// Finishes hardware sampling on registered devices.
void cPadInputManager::FinishDeviceSamples() {
    for (int slot = 0; slot < 4; slot++) {
        cPadInput* pad = mDevices[slot];
        if (pad) {
            pad->FinishHardwareSample();
        }
    }
}

// Advances registered device samples without new hardware input.
void cPadInputManager::AdvanceSamplesWithoutInput() {
    for (int slot = 0; slot < 4; slot++) {
        cPadInput* pad = mDevices[slot];
        if (pad) {
            pad->AdvanceWithoutInput();
        }
    }
}

// Clears two specified devices, or all registered devices if either slot is -1.
void cPadInputManager::ClearSamples(int firstSlot, int secondSlot) {
    if (firstSlot == -1 || secondSlot == -1) {
        for (int slot = 0; slot < 4; slot++) {
            cPadInput* pad = mDevices[slot];
            if (pad) {
                pad->ResetSamples();
            }
        }
    } else {
        mDevices[firstSlot]->ResetSamples();
        mDevices[secondSlot]->ResetSamples();
    }
}

// The default status hook reports success without changing the caller's status word.
int cPadInputManager::QueryStatus(int*) {
    return 1;
}

extern "C" int fn_802DCB5C(cPadRecord* record);
extern "C" void fn_802DCEC4(cPadRecord* record, int frame);
extern "C" void fn_802DD0BC(cPadRecord* record, int frame);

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
    mRecord.Update(++mSampleFrame);
    int edgeHold = mEdgeHoldFrames;
    for (int axis = GetAxisCount() - 1; axis >= 0; --axis) {
        if (mSampleState[axis].mStateAge < edgeHold) {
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

extern unsigned int lbl_806EFA04;

// Returns the raw word read by the pad backend query.
unsigned int ReadPadBackendWord() {
    return lbl_806EFA04;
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
        ReadPadRecordingInteger(handle, &offset, &changeCount);
        mChangeCount = changeCount;
        for (int i = 0; i < mChangeCount; ++i) {
            int frame;
            int channel;
            int sample;
            PadRecordTime time;
            ReadPadRecordingInteger(handle, &offset, &frame);
            ReadPadRecordingInteger(handle, &offset, &channel);
            ReadPadRecordingInteger(handle, &offset, &sample);
            ReadPadRecordingInteger(handle, &offset, &time.word);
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

// The base sampler has no hardware preparation work.
void cPadInput::BeginHardwareSample() {
}

// The base sampler has no hardware finalization work.
void cPadInput::FinishHardwareSample() {
}

// The default connection check reports the hardware pad's current state.
int cPadInput::CheckConnection() {
    return IsConnected();
}

// Reduces the directed difference to the nearest equivalent angle.
inline float WrapPadAngleDifference(float to, float from)
{
    float difference = to - from;
    difference -= (float)floor(difference * (float)(1.0 / (2.0 * M_PI)) + 0.5f) * (float)(2.0 * M_PI);
    return difference;
}

// Tests whether the headings are separated by less than one eighth of a turn.
bool IsPadAngleWithinEighthTurn(float from, float to)
{
    float difference = WrapPadAngleDifference(to, from);
    return fabsf(difference) < M_PI / 4.0f;
}

// Compares the shortest angular separation with the caller's tolerance in radians.
bool IsPadAngleWithinTolerance(float from, float to, float tolerance)
{
    float difference = WrapPadAngleDifference(to, from);
    return fabsf(difference) < tolerance;
}

// The owning controller system shuts its devices down before destroying the manager.
cPadInputManager::~cPadInputManager()
{
}

// The base manager has no work in this optional hook.
void cPadInputManager::Slot4()
{
}

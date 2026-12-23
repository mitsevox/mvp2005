// padinputmanager.cpp: the four controllers and the ring of their last samples. The file name is
// ours (docs/filemap.md).
#include "common/input/padinputmanager.h"
#include "common/input/padinput.h"
#include "gamelib/gamelib.h"
#include "gc/nativepad.h"
#include "realcore/realmem.h"

// How many samples of a controller are kept until the game reads them.
int gPadSampleCapacity = 10;

// The controller that is being sampled.
cPadInput* gSampledPad;

// Makes the controllers with their mappings, and room for the samples of each.
void cPadInputManager::InitializeDevices() {
    MEM_fill(mDevices, 0, sizeof(mDevices));
    MEM_fill(mSamples, 0, sizeof(mSamples));
    int count = InitializeNativePadBackend(mDevices, NUM_PADS);
    for (int slot = 0; slot < count; ++slot) {
        if (mDevices[slot]) {
            mDevices[slot]->Initialize();
            mSamples[slot] = new ((cMemHeap*)0) char[mDevices[slot]->GetStateSize() * gPadSampleCapacity];
        }
    }
    mReadIndex = 0;
    mWriteIndex = 0;
}

// Releases every hardware slot before platform teardown.
void cPadInputManager::ShutdownDevices() {
    for (int slot = 0; slot < NUM_PADS; ++slot) {
        ReleaseDevice(slot);
    }
    ShutdownNativePadBackend();
}

// Clears the slot before destroying its pad and sample storage.
void cPadInputManager::ReleaseDevice(int slot) {
    cPadInput* device = mDevices[slot];
    mDevices[slot] = 0;
    char* samples = mSamples[slot];
    mSamples[slot] = 0;
    delete device;
    delete[] samples;
}

// Counts devices registered in the four hardware slots.
int cPadInputManager::CountDevices() {
    int count = 0;
    for (int slot = 0; slot < NUM_PADS; slot++) {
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
    for (int slot = 0; slot < NUM_PADS; slot++) {
        gSampledPad = mDevices[slot];
        if (gSampledPad) {
            gSampledPad->BeginHardwareSample();
        }
    }
}

// Finishes hardware sampling on registered devices.
void cPadInputManager::FinishDeviceSamples() {
    for (int slot = 0; slot < NUM_PADS; slot++) {
        cPadInput* pad = mDevices[slot];
        if (pad) {
            pad->FinishHardwareSample();
        }
    }
}

// Takes a sample of every controller into the ring.
void cPadInputManager::SaveDeviceSamples() {
    for (int slot = 0; slot < NUM_PADS; ++slot) {
        if (mDevices[slot]) {
            char* sample = mSamples[slot] + mWriteIndex * mDevices[slot]->GetStateSize();
            mDevices[slot]->SampleState(sample);
        }
    }
    mWriteIndex = (mWriteIndex + 1) % (unsigned int)gPadSampleCapacity;
}

// Takes a sample of two controllers, which may be the same, or of all when either slot is -1.
void cPadInputManager::SaveSamples(int firstSlot, int secondSlot) {
    if (firstSlot == -1 || secondSlot == -1) {
        SaveDeviceSamples();
    } else {
        char* sample = mSamples[firstSlot] + mWriteIndex * mDevices[firstSlot]->GetStateSize();
        mDevices[firstSlot]->SampleState(sample);
        if (secondSlot != firstSlot) {
            char* sample = mSamples[secondSlot] + mWriteIndex * mDevices[secondSlot]->GetStateSize();
            mDevices[secondSlot]->SampleState(sample);
        }
        mWriteIndex = (mWriteIndex + 1) % (unsigned int)gPadSampleCapacity;
    }
}

// Gives every controller its next sample from the ring. Returns 0 when there is none left.
int cPadInputManager::RestoreDeviceSamples() {
    if (mReadIndex == mWriteIndex)
        return 0;
    for (int slot = 0; slot < NUM_PADS; ++slot) {
        if (mDevices[slot]) {
            char* sample = mSamples[slot] + mReadIndex * mDevices[slot]->GetStateSize();
            mDevices[slot]->SetState(sample);
            mDevices[slot]->UpdateSamples();
        }
    }
    mReadIndex = (mReadIndex + 1) % (unsigned int)gPadSampleCapacity;
    return 1;
}

// The same, but only steps the controllers on with what they have when advance is 0.
int cPadInputManager::ReadDeviceSamples(int advance) {
    if (mReadIndex == mWriteIndex)
        return 0;
    for (int slot = 0; slot < NUM_PADS; ++slot) {
        if (mDevices[slot]) {
            char* sample = mSamples[slot] + mReadIndex * mDevices[slot]->GetStateSize();
            if (advance)
                mDevices[slot]->SetState(sample);
            mDevices[slot]->UpdateSamples();
        }
    }
    if (advance)
        mReadIndex = (mReadIndex + 1) % (unsigned int)gPadSampleCapacity;
    return 1;
}

// Gives two controllers, which may be the same, their next sample, or all when either slot is -1. A
// controller that plays a recording back does not take the sample.
int cPadInputManager::ReadSamples(int firstSlot, int secondSlot) {
    if (mReadIndex == mWriteIndex)
        return 0;
    if (firstSlot == -1 || secondSlot == -1)
        return RestoreDeviceSamples();
    char* sample = mSamples[firstSlot] + mReadIndex * mDevices[firstSlot]->GetStateSize();
    if (!mDevices[firstSlot]->IsPlayingBack())
        mDevices[firstSlot]->SetState(sample);
    mDevices[firstSlot]->UpdateSamples();
    if (secondSlot != firstSlot) {
        char* sample = mSamples[secondSlot] + mReadIndex * mDevices[secondSlot]->GetStateSize();
        if (!mDevices[secondSlot]->IsPlayingBack())
            mDevices[secondSlot]->SetState(sample);
        mDevices[secondSlot]->UpdateSamples();
    }
    mReadIndex = (mReadIndex + 1) % (unsigned int)gPadSampleCapacity;
    return 1;
}

// Advances registered device samples without new hardware input.
void cPadInputManager::AdvanceSamplesWithoutInput() {
    for (int slot = 0; slot < NUM_PADS; slot++) {
        cPadInput* pad = mDevices[slot];
        if (pad) {
            pad->AdvanceWithoutInput();
        }
    }
}

// Clears two specified devices, or all registered devices if either slot is -1.
void cPadInputManager::ClearSamples(int firstSlot, int secondSlot) {
    if (firstSlot == -1 || secondSlot == -1) {
        for (int slot = 0; slot < NUM_PADS; slot++) {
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

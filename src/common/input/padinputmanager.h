// padinputmanager.h: cPadInputManager, the four controllers and their last samples. The pads are
// sampled more often than the game reads them, so each sample waits in a ring. Names are ours
// (evidence.tsv).
#ifndef MVP2005_PADINPUTMANAGER_H
#define MVP2005_PADINPUTMANAGER_H

class cPadInput;

class cPadInputManager {
public:
    enum { NUM_PADS = 4 };

    cPadInputManager() {}
    virtual ~cPadInputManager() {}
    virtual void InitializeDevices();
    virtual void ShutdownDevices();
    virtual void OnFrameAdvanced() {}
    virtual int QueryStatus(int* status);
    virtual void BeginDeviceSamples();
    virtual void FinishDeviceSamples();
    virtual void SaveSamples(int firstSlot, int secondSlot);
    virtual int ReadSamples(int firstSlot, int secondSlot);
    virtual void AdvanceSamplesWithoutInput();
    virtual void ClearSamples(int firstSlot, int secondSlot);
    virtual int ReadDeviceSamples(int advance);
    virtual void SaveDeviceSamples();
    virtual int RestoreDeviceSamples();

    void ReleaseDevice(int slot);
    int CountDevices();
    cPadInput* GetDevice(int slot);

    cPadInput* GetPad(int slot) const { return mDevices[slot]; }

    int mReadIndex;  // the next sample of the ring to read
    int mWriteIndex; // the next to write
    cPadInput* mDevices[NUM_PADS];
    char* mSamples[NUM_PADS]; // for each controller a ring of samples, each GetStateSize() long
};

// The manager of the game. It always samples all four controllers.
class cNativePadInputManager : public cPadInputManager {
public:
    cNativePadInputManager() {}
    virtual ~cNativePadInputManager() {}
    virtual void SaveSamples(int firstSlot, int secondSlot) { SaveDeviceSamples(); }
    virtual int ReadSamples(int firstSlot, int secondSlot) { return RestoreDeviceSamples(); }
    virtual void AdvanceSamplesWithoutInput() { cPadInputManager::AdvanceSamplesWithoutInput(); }
    virtual void ClearSamples(int firstSlot, int secondSlot)
    {
        cPadInputManager::ClearSamples(firstSlot, secondSlot);
    }
};

#endif

#ifndef MVP2005_PADINPUTMANAGER_H
#define MVP2005_PADINPUTMANAGER_H

class cPadInput;

// In progress. Owns the four device slots and dispatches sampling and reset operations.
class cPadInputManager {
public:
    virtual ~cPadInputManager();
    virtual void InitializeDevices();
    virtual void ShutdownDevices();
    virtual void Slot4();
    virtual int QueryStatus(int* status);
    virtual void BeginDeviceSamples();
    virtual void FinishDeviceSamples();
    virtual void Slot8(int firstSlot, int secondSlot);
    virtual int Slot9(int firstSlot, int secondSlot);
    virtual void AdvanceDeviceSamples();
    virtual void ClearDeviceSamples(int firstSlot, int secondSlot);
    virtual int ReadDeviceSamples(int advance);

    void ReleaseDevice(int slot);
    int CountDevices();
    cPadInput* GetDevice(int slot);
    void AdvanceSamplesWithoutInput();
    void ClearSamples(int firstSlot, int secondSlot);

    char mPad00[8]; // Two words cleared during initialization, with unresolved roles.
    cPadInput* mDevices[4];
    char* mCaptureBuffers[4];
};

// Owns the controller manager between input-system startup and teardown.
class cControllerSystem {
public:
    cControllerSystem();
    virtual ~cControllerSystem();
};

#endif

#ifndef UNK_NATIVEPAD_H
#define UNK_NATIVEPAD_H

#include "unk/padrecord.h"

// In progress. GameCube pad backend with live connection and native axis storage.
class cNativePad : public cPadInput {
public:
    cNativePad(int port);
    virtual ~cNativePad();
    virtual int IsConnected();
    virtual int GetAxisCount();
    virtual float GetAxis(int axis);
    virtual void SetAxis(int axis, float value);
    virtual const char* GetBackendName();

private:
    int mConnected;
    float mAxes[21];
    unsigned char mUnknown15D8[0x2C]; // Unmodeled sample clock and hardware state following the axes.
};

extern "C" void ShutdownNativePadBackend();

#endif

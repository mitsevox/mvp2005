// Native controller backend. The original unit name is unresolved.
#include "unk/nativepad.h"
#include "unk/platformruntime.h"
#include "gamelib/gamelib.h"

extern const char* lbl_80615848;

// Sets the sampling interval and opens the requested controller ports.
extern "C" int InitializeNativePadBackend(cPadInput** pads, int count)
{
    SISetSamplingRate(1);
    for (int i = 0; i < count; ++i)
        pads[i] = new ((cMemHeap*)0) cNativePad(i);
    return count;
}

// The manager already releases the ports individually.
extern "C" void ShutdownNativePadBackend()
{
}

// Returns the connection status captured by the backend.
int cNativePad::IsConnected()
{
    return mConnected;
}

// Bounds iteration over the backend’s axis samples.
int cNativePad::GetAxisCount()
{
    return sizeof(mAxes) / sizeof(mAxes[0]);
}

// Reads one native sampled axis.
float cNativePad::GetAxis(int axis)
{
    return mAxes[axis];
}

// Replaces one sampled axis during playback.
void cNativePad::SetAxis(int axis, float value)
{
    mAxes[axis] = value;
}

// Returns the backend identifier shared by both native pad variants.
const char* cNativePad::GetBackendName()
{
    return lbl_80615848;
}

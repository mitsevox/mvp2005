#ifndef NATIVE_RENDER_MODEL_H
#define NATIVE_RENDER_MODEL_H

#include "common/animation/animactor.h"
#include "gamelib/tunables.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "common/render/beastlight.h"
#include "common/render/renderclientpool.h"

namespace EAGL {
class TAR;
}

// The names of the two viewport records the code asks for itself.
extern const char* gViewportTypeName;
extern const char* gFullScreenViewportName;

// A part of the screen that a view is drawn to. Positions and sizes are fractions of the screen.
class cViewport : public cTunables {
public:
    cViewport();
    virtual void Register();
    virtual const char* GetName() { return gViewportTypeName; }
    virtual unsigned int GetTypeId() { return 0xE33E6A08; }
    virtual cTunables* Create();
    // Keeps every number between 0 and 1.
    virtual void Slot8(unsigned int nameHash);

    static cViewport* Find(const char* name);
    static cViewport* Find(unsigned int nameHash);

    // Gives the place that is this far from this record to another one, or this one's own.
    void Blend(const cViewport* to, float fraction, float* x, float* y, float* width,
               float* height) const;

    // EA's names, from Register.
    float mX;                // 0x04 the middle
    float mY;                // 0x08
    float mWidth;            // 0x0C
    float mHeight;           // 0x10
    bool mLowDetail;         // 0x14
    bool mWidescreenPos;     // 0x18
    bool mUsePIPReplayFrame; // 0x1C a frame is drawn round it, as round a replay
};

#endif

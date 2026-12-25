#ifndef NATIVE_RENDER_MODEL_H
#define NATIVE_RENDER_MODEL_H

#include "common/animation/animactor.h"
#include "gamelib/tunables.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "common/render/beastlight.h"

namespace EAGL {
class TAR;
}

// The clients that draw flat shapes over the picture. In progress: the allocation establishes its
// full extent.
class cRenderClientPool : public cAnimClient {
public:
    cRenderClientPool(int, int, int, int);
    virtual void ClientSlot5();
    virtual void Update();
    void SetKeepPrimary(int keep);
    void ResetQueues();
    void ClearQueues();
    void ClearPrimaryQueues();
    void ClearAlternateQueue();
    // Queues a texture, by its corners on the screen and in the texture.
    void AddTexture(EAGL::TAR* texture, const COORD2* corners, const COORD2* textureCorners,
                    unsigned char layer, cFloatColor colour, bool unk6, bool unk7);

private:
    int mKeepPrimary; // A reset preserves the primary queues while this is set.
    char mPad28[4]; // Other pool state.

public:
    int mUnk2C; // Cleared before the front end draws.

private:
    char mPad30[0xE8]; // Other pool state before the queue counts.
    int mPrimaryCount;
    int mAlternateCount;
    int mTextCount;
    int mTextLengths[6];
    char mPad13C[0x2C]; // Queue buffers and other pool storage.
};

// The names of the two viewport records the code asks for itself.
extern const char* lbl_8062014C;
extern const char* lbl_80620150;

// A part of the screen that a view is drawn to. Positions and sizes are fractions of the screen.
class cViewport : public cTunables {
public:
    cViewport();
    virtual void Register();
    virtual const char* GetName() { return lbl_8062014C; }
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

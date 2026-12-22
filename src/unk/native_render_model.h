#ifndef NATIVE_RENDER_MODEL_H
#define NATIVE_RENDER_MODEL_H

#include "common/animation/animactor.h"
#include "common/parsable.h"
#include "eagl/irradiance.h"
#include "gamelib/tunables.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"

namespace EAGL {
class TAR;
}
class cActorRenderClient;
class cPresentationView;

// Shared render clients. In progress: the allocations establish their full extents.
class cSharedRenderClient : public cAnimClient {
public:
    cSharedRenderClient(int capacity);
    virtual void ClientSlot5();
    virtual void Update();

    char mPad24[4]; // Unrecovered client storage.
    int mUnk28;     // 0x28 unknown use: set before a quad is drawn
    char mPad2C[0xD0]; // Unrecovered client storage.
};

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

// Registry records. In progress: the allocation sizes establish their extents.
class cParticleEmitter : public cTunables {
public:
    cParticleEmitter();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static cParticleEmitter* Find(unsigned int nameHash);

private:
    char mPad04[0xA4]; // Unrecovered emitter record.
};

class cFxSystem : public cTunables {
public:
    cFxSystem();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static cFxSystem* Find(unsigned int nameHash);

private:
    char mPad04[0x1D8]; // Unrecovered system record.
};

class cBeastLight : public cTunables {
public:
    cBeastLight();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    // The ballpark's record.
    static cBeastLight* Get();
    // Lights a player's body and head for the area of the ballpark they stand in.
    void LightPlayer(cActorRenderClient* body, cActorRenderClient* head, int area, int isRight,
                     cPresentationView* view, int track, int unused, float amount);

private:
    char mPad04[0xC00]; // Unrecovered light record.

public:
    EAGL::Irradiance mIrradiance[4]; // 0xC04 the first lights a new scene

private:
    char mPadE84[0x2D8]; // Unrecovered light record.
};

// The light that reaches a surface from each direction, as the 30 coefficients that
// Irradiance::InitByHarmonics takes. There is a set for the sky, for the stadium, for the ground and,
// it seems, for particles. The text separates them with commas.
class cIrradCoefficients : public cParsable {
public:
    cIrradCoefficients();
    virtual ~cIrradCoefficients();
    virtual void Parse(const char* text, int size);

    float mValues[4][30];
};

class cBeastIrradBlock : public cTunables {
public:
    cBeastIrradBlock();
    virtual ~cBeastIrradBlock();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    cIrradCoefficients mIrradCoefficients; // 0x04
};

class cBeastScalability : public cTunables {
public:
    cBeastScalability();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static cBeastScalability* Find(const char* name);

private:
    char mPad04[0x58]; // Unrecovered scalability record.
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
    virtual void Slot8();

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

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

// Shared render clients. In progress: the allocations establish their full extents.
class cSharedRenderClient : public cAnimClient {
public:
    cSharedRenderClient(int capacity);

    char mPad24[4]; // Unrecovered client storage.
    int mUnk28;     // 0x28 unknown use: set before a quad is drawn
    char mPad2C[0xD0]; // Unrecovered client storage.
};

class cRenderClientPool : public cAnimClient {
public:
    cRenderClientPool(int, int, int, int);
    void SetKeepPrimary(int keep);
    void ResetQueues();
    void ClearQueues();
    void ClearPrimaryQueues();
    void ClearAlternateQueue();
    // Queues a texture, by its corners on the screen and in the texture.
    void AddTexture(EAGL::TAR* texture, const COORD2* corners, const COORD2* textureCorners, int unk4,
                    cFloatColor colour, int unk6, int unk7);
    void AddTexture(EAGL::TAR* texture, const COORD2* corners, const COORD2* textureCorners, int unk4,
                    cFloatColor colour)
    {
        AddTexture(texture, corners, textureCorners, unk4, colour, 0, 0);
    }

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

class cViewport : public cTunables {
public:
    cViewport();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static cViewport* Find(const char* name);
    static cViewport* Find(unsigned int nameHash);

private:
    char mPad04[0x1C]; // Unrecovered viewport record.
};

#endif

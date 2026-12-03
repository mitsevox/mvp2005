#ifndef NATIVE_RENDER_MODEL_H
#define NATIVE_RENDER_MODEL_H

#include "common/animation/animactor.h"
#include "gamelib/tunables.h"

// Shared render clients. In progress: the allocations establish their full extents.
class cSharedRenderClient : public cAnimClient {
public:
    cSharedRenderClient(int capacity);

private:
    char mPad24[0xD8]; // Unrecovered client storage.
};

class cRenderClientPool : public cAnimClient {
public:
    cRenderClientPool(int, int, int, int);

private:
    char mPad24[0x144]; // Unrecovered pool storage.
};

// Holds the shared render client while this owner uses it. In progress: only the slot is known.
class cSharedRenderClientHandle {
public:
    ~cSharedRenderClientHandle();
    void Initialize();
    void Release();

private:
    cSharedRenderClient* mClient;
    char mPad04[0x14]; // Member state initialized by the retail constructor.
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

private:
    char mPad04[0x1158]; // Unrecovered light record.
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

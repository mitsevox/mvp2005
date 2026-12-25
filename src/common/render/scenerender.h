// scenerender.h: the objects that draw what is in a scene besides its actors: the crowd, the flags,
// the particles and the interface over the play. A scene makes one of each. The class names are
// ours, read from the name each constructor gives its object. In progress: only what the scene uses
// is declared.
#ifndef SCENERENDER_H
#define SCENERENDER_H

#include "common/animation/animactor.h"
#include "common/render/crowdrender.h"

// The ballpark's flags ("FlagRender", constructor 0x80308D30).
class cFlagRender : public cAnimClient {
public:
    cFlagRender(cTPScene* scene);
    virtual ~cFlagRender();
    virtual void ClientSlot5();
    virtual void Update();

private:
    char mPad24[0x70];
};

// A client with one member of its own (constructor 0x802FF6B4). What it draws is unknown.
class Unk802FF6B4 : public cAnimClient {
public:
    Unk802FF6B4(cTPScene* scene);
    virtual ~Unk802FF6B4();
    virtual void ClientSlot5();
    virtual void Update();

    void Reset();

private:
    char mPad24[0x44];
};

// Keeps the three small pictures of the bases in the scene's layers 2 to 4 (constructor 0x802FD1D4).
class cSceneUnk724 : public cAnimClient {
public:
    cSceneUnk724(cTPScene* scene);
    virtual ~cSceneUnk724();
    virtual void ClientSlot5();
    virtual void Update();

private:
    char mPad24[0x4C];
};

// The actor of the ballpark's big screen (constructor 0x8030B000).
class Unk8030B000 : public cAnimActor {
public:
    Unk8030B000(cTPScene* scene);
    virtual ~Unk8030B000();
};

#endif

// scenerender.h: the objects that draw what is in a scene besides its actors: the crowd, the flags,
// the particles and the interface over the play. A scene makes one of each. The class names are
// ours, read from the name each constructor gives its object. In progress: only what the scene uses
// is declared.
#ifndef SCENERENDER_H
#define SCENERENDER_H

#include "common/animation/animactor.h"

struct Unk8031AC48;
struct Unk8031B880;

// The spectators in the stands ("CrowdRender", constructor 0x80306494).
class cCrowdRender : public cAnimClient {
public:
    cCrowdRender(cTPScene* scene);
    virtual ~cCrowdRender();
    virtual void ClientSlot5();
    virtual void Update();

    // Sits everyone down again for another game.
    void Reset();

    void SetAttendance(float attendance) { mAttendance = attendance; }

    int mUnk24; // 0x24 the scene sets it on the crowd it makes for a game

private:
    char mPad28[0x2AC];
    float mAttendance; // 0x2D4 the part of the park that is full
    char mPad2D8[0xC];
};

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

// Square pictures that face the camera and are drawn together (constructor 0x8030B188).
class cSpriteBatch {
public:
    cSpriteBatch(int capacity);
    virtual ~cSpriteBatch();

    void Clear() { mCount = 0; }

private:
    char mPad00[0x50];
    int mCount;
    char mPad54[0x880];
};

// Dust, smoke and fireworks ("ParticleManager", constructor 0x8030CFF4).
class cParticleManager : public cAnimClient {
public:
    cParticleManager(cTPScene* scene);
    virtual ~cParticleManager();
    virtual void ClientSlot5();
    virtual void Update();

    // Puts out everything that is burning or blowing.
    void Reset();

    cSpriteBatch* GetSprites() { return &mSprites; }

private:
    char mPad24[0x8C];
    cSpriteBatch mSprites; // 0xB0
};

// Two objects that draw ten things each, all off at first (constructors 0x8031A7CC and 0x8031B4EC).
// What they draw is unknown.
class Unk8031A7CC : public cAnimClient {
public:
    Unk8031A7CC(cTPScene* scene);
    virtual ~Unk8031A7CC();
    virtual void ClientSlot5();
    virtual void Update();

    Unk8031AC48* mAnimations; // 0x24 the ballpark's pictures that move
private:
    char mPad28[0x48];
public:
    int mAnimationCount; // 0x70
private:
    char mPad74[0xC8];
};

class Unk8031B4EC : public cAnimClient {
public:
    Unk8031B4EC(cTPScene* scene);
    virtual ~Unk8031B4EC();
    virtual void ClientSlot5();
    virtual void Update();

    Unk8031B880* mAnimations; // 0x24 the ballpark's models that move
    int mAnimationCount; // 0x28

private:
    char mPad2C[0xC0];
};

// One of the things that move around the ballpark. In progress: only its actor is known.
struct Unk8031C228
{
    char mPad000[0x120];
    cAnimActor* mActor; // 0x120
};

// Finds one of the ballpark's things by its name. 0 without it.
extern "C" Unk8031C228* fn_8031C228(Unk8031B4EC* things, const char* name);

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

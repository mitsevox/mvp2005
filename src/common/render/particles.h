// particles.h: dust, smoke and fireworks. An effect ("cFxSystem") is up to five emitters that start one
// after the other, and an emitter ("cParticleEmitter") sends out one kind of particle. Both are tuning
// records. The two class names and the members Register lists are EA's; the rest are ours
// (evidence.tsv).
#ifndef PARTICLES_H
#define PARTICLES_H

#include "common/animation/animactor.h"
#include "gamelib/tunables.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "common/render/particlebuffer.h"
#include "common/render/posetrack.h"

class cTPScene;

// How many particles can be on the screen at a time.
enum {
    MAX_PARTICLES = 440
};

// What EmitterType can be. The names are EA's.
enum eParticleEmitterType {
    PARTICLE_EMITTER_DEFAULT,
    PARTICLE_EMITTER_SIMPLIFIED,
    PARTICLE_EMITTER_CLONED
};

// The effects, in the order of the list of their names.
enum eParticleEffect {
    FX_PERSISTENT,
    FX_HOMERUN_FIREWORKS_01,
    FX_HOMERUN_FIREWORKS_02,
    FX_HOMERUN_FIREWORKS_03,
    FX_EOG_FIREWORKS_01,
    FX_EOG_WS_FIREWORKS_01,
    FX_EOG_WS_FIREWORKS_02,
    FX_EOG_WS_FIREWORKS_03,
    FX_EOG_WS_FIREWORKS_04,
    FX_FIREWORKS_05,
    FX_FIREWORKS_06,
    FX_DUSTSLIDE,
    FX_DUSTSLIDE2,
    FX_DUSTSLIDE3,
    FX_EXPLODE,
    FX_HIT,
    FX_TEST_SYSTEM,
    NUM_FX
};

// A number, and how far a particle's own number can be from it.
struct cParticleRange {
    float mValue;
    float mVariance;
};

class cParticleEmitter : public cTunables {
public:
    enum {
        MAX_MESHES = 6,
        NUM_RANDOMS = 1024
    };

    cParticleEmitter();
    virtual ~cParticleEmitter();
    virtual void Register();
    virtual const char* GetName() { return "cParticleEmitter"; }
    virtual unsigned int GetTypeId() { return 0xD99143B6; }
    virtual cTunables* Create();
    // Keeps the emitter from sending out more particles than there is room for.
    virtual void OnLoaded(unsigned int nameHash);

    static cParticleEmitter* Find(unsigned int nameHash);

    // Makes the texture from the ballpark's file.
    void LoadTexture();
    void ReleaseTexture();
    // The next number from -1 to 1 of the list of random numbers.
    float GetRandom(int* index);
    // A random number in a range.
    float GetRandom(const cParticleRange* range, int* index);

    cParticleRange mLife;        // 0x04 in seconds
    int mBlend;                  // 0x0C eParticleBlend
    EAGL::TAR* mTexture;         // 0x10
    int mTextureName;            // 0x14 its place in the list of names
    int mType;                   // 0x18 eParticleEmitterType
    int mMeshCount;              // 0x1C
    COORD3 mMeshes[MAX_MESHES];  // 0x20 where a cloned emitter shows its particles again
    float mSpread;               // 0x68 in degrees
    cParticleRange mVelocity;    // 0x6C
    float mAccelerationY;        // 0x74
    float mStartSize;            // 0x78
    float mEndSize;              // 0x7C
    cParticleRange mAngle;       // 0x80 in degrees
    cParticleRange mSpin;        // 0x88 in degrees a second
    float mEmissionRate;         // 0x90 particles a second
    float mDuration;             // 0x94 in seconds; less than 0 for an emitter that does not stop
    COORD3 mDirection;           // 0x98
    int mFirstRandom;            // 0xA4 where the emitter starts in the list of random numbers

    // Numbers from -1 to 1. Each emitter starts at a place of its own in the list.
    static float sRandoms[NUM_RANDOMS];
};

// The two or three colours that a particle goes through.
class cParticleColours {
public:
    enum {
        MAX_COLOURS = 3
    };

    cParticleColours();
    // Sets when a particle has its second colour of three, from 0 to 1.
    void SetMiddle(float middle);

    cFloatColor mColours[MAX_COLOURS]; // 0x00
    int mNumColours;                   // 0x30
    float mMiddle;                     // 0x34
    float mBeforeScale;                // 0x38 1 over the time before the middle
    float mAfterScale;                 // 0x3C 1 over the time after it
};

// One emitter of an effect.
struct cFxEmitter {
    cFxEmitter() : mEmitter(0), mName(0), mTime(0.0f), mPlace(gZeroCoord3) {}
    ~cFxEmitter() {}

    cParticleEmitter* mEmitter; // 0x00
    unsigned int mName;         // 0x04
    float mTime;                // 0x08 how long after the effect it starts
    COORD3 mPlace;              // 0x0C
    cParticleColours mColours;  // 0x18
};

class cFxSystem : public cTunables {
public:
    enum {
        MAX_EMITTERS = 5
    };

    cFxSystem();
    virtual ~cFxSystem();
    virtual void Register();
    virtual const char* GetName() { return "cFxSystem"; }
    virtual unsigned int GetTypeId() { return 0x77F3B9AB; }
    virtual cTunables* Create();
    virtual void CopyOwnedDataTo(cTunables* destination);
    // Makes the colours and the textures ready.
    virtual void OnLoaded(unsigned int nameHash);

    static cFxSystem* Find(unsigned int nameHash);

    // Finds the emitters and loads their textures.
    void LoadEmitters();
    void ReleaseEmitters();
    void Start();
    // Works out when the last particle is gone. An endless effect has no end.
    void SetEndTime(int isEndless);
    void SetPlace(const COORD3* place, const COORD3* direction);
    // Whether one of the emitters does not stop.
    int HasEndlessEmitter() const
    {
        int isEndless = 0;
        for (int i = 0; i < mNumEmitters; ++i) {
            if (mEmitters[i].mEmitter && mEmitters[i].mEmitter->mDuration < 0.0f) {
                isEndless = 1;
                break;
            }
        }
        return isEndless;
    }

    int mIsActive;       // 0x004
    int mLooping;        // 0x008
    float mStartTime;    // 0x00C
    float mEndTime;      // 0x010
    float mVelocity;     // 0x014
    float mFriction;     // 0x018
    int mNumEmitters;    // 0x01C
    cFxEmitter mEmitters[MAX_EMITTERS]; // 0x020
    float mStrength;     // 0x1D8 how strong the effect is, from 0 to 1
};

// All the effects of a scene ("ParticleManager").
class cParticleManager : public cAnimClient {
public:
    cParticleManager(cTPScene* scene);
    virtual ~cParticleManager();
    virtual void UpdateFrame();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);

    // Puts out everything that is burning or blowing.
    void Reset();
    // Starts an effect at a place. If it is going on already, one of the effects after it in the list
    // is started instead, trying this many of them.
    void Start(int effect, const COORD3* place, const COORD3* direction, int tries, float strength);
    // Starts an effect at its own place.
    void Start(int effect);
    void LoadSystems();
    static void ReleaseSystems();
    // The squares, which the camera flashes in the stands are drawn with too.
    cParticleBuffer* GetBuffer() { return &mBuffer; }

private:
    // Draws the random numbers, stops the effects and loads them again.
    void Initialize();

    cPoseTrack mTracks[6];      // 0x24
    cFxSystem* mSystems[NUM_FX]; // 0x6C
    cParticleBuffer mBuffer;    // 0xB0
};

#endif

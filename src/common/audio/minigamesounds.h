// minigamesounds.h: the listeners for the home run derby and for the batting, pitching and fielding
// minigames. The names of the classes are ours.
#ifndef MINIGAMESOUNDS_H
#define MINIGAMESOUNDS_H

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/audio/scenesounds.h"

// The sounds of the home run derby.
class DerbySounds : public SceneSounds
{
public:
    DerbySounds(int mode);
    virtual ~DerbySounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    // What each of the cues is done by.
    struct CueInfo
    {
        int mAction;
        void (DerbySounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 5
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnWalk(int scene, cGameEvent* payload);
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnUmpireSignal(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void OnFairHomeRun();
    void OnBallCollide(int scene);

    void Start(int cue);
    void PlayHit(int cue);
    void PlayHitReaction(int cue);
    void PlayStrikeReaction(int cue);
    void PlayStrikeoutReaction(int cue);

    // By scene. What has happened to the last pitch.
    int mHitHeard[NUM_SOUND_SCENES];      // 0x0BC
    int mReacted[NUM_SOUND_SCENES];       // 0x0C8
    int mOverWall[NUM_SOUND_SCENES];      // 0x0D4
    int mStruck[NUM_SOUND_SCENES];        // 0x0E0
    int mStrikes[NUM_SOUND_SCENES];       // 0x0EC
    int mBalls[NUM_SOUND_SCENES];         // 0x0F8
    int mHitByPitch[NUM_SOUND_SCENES];    // 0x104
    int mCrowdScenes[NUM_SOUND_SCENES];   // 0x110 the crowd's number for the scene, or -1
    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x11C
    int mReady;                           // 0x128
    int mUnk12C;                          // 0x12C
    int mGames;                           // 0x130
    int mScenesEntered;                   // 0x134
    int mStarted;                         // 0x138
    int mMusicOn;                         // 0x13C
    int mUnk140;                          // 0x140
};

// The sounds of the batting minigame.
class BattingSounds : public SceneSounds, public cLibNodeUser
{
public:
    BattingSounds(int mode);
    virtual ~BattingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

    // Waits for no event of its own; they come through GameSounds.
    virtual void OnEvent(int event, cGameEvent* payload, int value) {}

private:
    struct CueInfo
    {
        int mAction;
        void (BattingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 5
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnTargetCollision(int scene, cGameEvent* payload);
    void OnWalk(int scene, cGameEvent* payload);
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnUmpireSignal(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void OnBallCollide(int scene, cGameEvent* payload);

    void Start(int cue);
    void PlayHit(int cue);
    void PlayHitReaction(int cue);
    void PlayStrikeReaction(int cue);
    void PlayStrikeoutReaction(int cue);

    int mHitHeard[NUM_SOUND_SCENES];      // 0x0C8
    int mOverWall[NUM_SOUND_SCENES];      // 0x0D4
    int mStruck[NUM_SOUND_SCENES];        // 0x0E0
    int mStrikes[NUM_SOUND_SCENES];       // 0x0EC
    int mBalls[NUM_SOUND_SCENES];         // 0x0F8
    int mHitByPitch[NUM_SOUND_SCENES];    // 0x104
    int mCrowdScenes[NUM_SOUND_SCENES];   // 0x110 always -1
    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x11C
    int mReady;                           // 0x128
    int mUnk12C;                          // 0x12C
    int mGames;                           // 0x130
    int mScenesEntered;                   // 0x134
    int mStarted;                         // 0x138
    int mMusicOn;                         // 0x13C
    int mAmbienceSlot;                    // 0x140
    // The sounds of the things that move around the ballpark.
    int* mPropSlots;                      // 0x144 -1 before the first
    int* mPropSounds;                     // 0x148
    int mUnk14C;                          // 0x14C
};

// The sounds of the pitching minigame.
class PitchingSounds : public SceneSounds
{
public:
    PitchingSounds(int mode);
    virtual ~PitchingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    struct CueInfo
    {
        int mAction;
        void (PitchingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 1
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void PlayPitch(cTPScene* scene, cAnimActor* ball, int speed);

    void Start(int cue);

    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x0BC
    int mGames;                           // 0x0C8
    int mScenesEntered;                   // 0x0CC
    int mAmbienceSlot;                    // 0x0D0
    int mReady;                           // 0x0D4
    int mStarted;                         // 0x0D8
    int mMusicOn;                         // 0x0DC
    int mUnkE0;                           // 0x0E0
};

// The sounds of the throwing practice, the fielding minigame.
class FieldingSounds : public SceneSounds
{
public:
    FieldingSounds(int mode);
    virtual ~FieldingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    struct CueInfo
    {
        int mAction;
        void (FieldingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 1
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnCatch(int scene, cGameEvent* payload);

    void Start(int cue);

    int mGames;                           // 0x0BC
    int mScenesEntered;                   // 0x0C0
    int mAmbienceSlot;                    // 0x0C4
    int mReady;                           // 0x0C8
    int mStarted;                         // 0x0CC
    int mMusicOn;                         // 0x0D0
    int mButtonHeld;                      // 0x0D4
};

#endif

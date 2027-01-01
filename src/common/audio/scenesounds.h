// scenesounds.h: what the listeners have in common that turn what happens in a scene into sounds. There is
// one class of them for each kind of game. The names of the classes are ours.
#ifndef SCENESOUNDS_H
#define SCENESOUNDS_H

#include "common/ai/general/basedirections.h"
#include "common/audio/audio.h"
#include "common/audio/gamesounds.h"

class cAnimActor;
class cAudioAIMixer;
class cPlayer;

enum
{
    NUM_SOUND_CUES = 10,
    NUM_SOUND_PROPS = 3
};

// What a listener does a while after something has happened. A full game has a function for each but
// CUE_HIT, CUE_HIT_REACTION and CUE_START, which are for the minigames; those also use CUE_STRIKE. Nothing
// happens for the two that are named by number.
enum
{
    CUE_NONE = -1,
    CUE_JUDGE_HIT,
    CUE_HIT,
    CUE_HIT_REACTION,
    CUE_NEW_BATTER,
    CUE_BALL,
    CUE_STRIKE,
    CUE_STRIKEOUT,
    CUE_PLAY_SETTLED,
    CUE_NEXT_PLAY,
    CUE_BALL_THROUGH,
    CUE_CHECK_PLAY_END,
    CUE_WALK,
    CUE_FINISH_WALK,
    CUE_SAVE_OUTFIELDERS,
    CUE_UNUSED,
    CUE_THROW,
    CUE_BAD_THROW,
    CUE_START_PLAY,
    CUE_CHECK_NEXT_BATTER,
    CUE_HOME_RUN_FLIGHT,
    CUE_HOME_RUN_END,
    CUE_SAVE_PITCH_SPEED,
    CUE_START_INNING,
    CUE_RUNNER_RETURN,
    CUE_BALL_IN_FLIGHT,
    CUE_FLY_OUT,
    CUE_STEAL_ATTEMPT,
    CUE_START,
    CUE_SUBSTITUTION,
    CUE_DOUBLE_SWITCH,
    CUE_RUNNERS_GOING,
    CUE_RUN_SCORED,
    CUE_STOLEN_BASE,
    CUE_PAST_MOUND,
    CUE_GAME_OVER,
    CUE_HOME_RUN_DITTY,
    CUE_CALL_FOR_BALL,
    CUE_FIELDER_SWITCH,
    CUE_INNING_BREAK,
    CUE_LATE_CALL,
    CUE_BULLPEN_CHANGE,
    CUE_MOUND_CHARGE,
    CUE_EJECTION_CALL,
    CUE_MISSED_DIVE,
    CUE_MISSED_JUMP,
    CUE_MISSED_FOUL,
    CUE_TAG_UP,
    CUE_FOUL,
    CUE_FOUL_GROUNDER,
    CUE_CLOSE_AT_FIRST,
    CUE_BUNT_ABORT,
    CUE_RUNNER_COLLISION,
    CUE_FORCE_PLAY
};

// What the umpire calls out. The sound event is given the number.
enum
{
    UMPIRE_CALL_FIRST_BASE = 1, // Safe, by the base that the umpire stands nearest to, as the next three.
    UMPIRE_CALL_SECOND_BASE,
    UMPIRE_CALL_THIRD_BASE,
    UMPIRE_CALL_HOME_PLATE,
    UMPIRE_CALL_BALL,
    UMPIRE_CALL_BALL_FOUR,
    UMPIRE_CALL_FOUL,
    UMPIRE_CALL_STRIKE_ONE,
    UMPIRE_CALL_STRIKE_TWO,
    UMPIRE_CALL_STRIKE_THREE,
    UMPIRE_CALL_OUT,
    UMPIRE_CALL_CHECKED = 13, // Of a checked swing, as the next.
    UMPIRE_CALL_SWUNG,
    UMPIRE_CALL_EJECTION = 16
};

// Something that is to be done after a number of ticks.
struct SoundCue
{
    int mAction;
    int mTicks; // 0 for an entry that is free.
    int mScene;
};

// Makes the sounds of up to three scenes that show the same kind of game.
class SceneSounds
{
public:
    SceneSounds(int mode);
    virtual ~SceneSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value) = 0;
    virtual void SetIntensity(int scene, float intensity) = 0;
    virtual void UnusedSoundHook(int scene, float value) = 0;
    virtual void Update() = 0;
    virtual void StartGame() = 0;
    virtual int AddScene(cTPScene* scene) = 0;
    virtual void RemoveScene(int scene) = 0;
    virtual void OnSkip() {}
    virtual void ClearCues();

protected:
    void PlayBatSwing(cTPScene* scene);
    void PlayBatDrop(cTPScene* scene, COORD3 position);
    void PlayBatBreak(cTPScene* scene, COORD3 position);
    void PlayBatHit(cTPScene* scene, int speed);
    void PlayHitByPitch(cTPScene* scene, int speed);
    void PlayCatch(cTPScene* scene, int position, int kind, int speed);
    void PlayWarmupCatch(cTPScene* scene, cPlayer* catcher);
    void PlayCollision(cTPScene* scene, cPlayer* player);
    void PlaySlide(cTPScene* scene);
    void PlayThrow(cTPScene* scene, cAnimActor* ball, int pitched, int speed);
    void PlayUmpireCall(cTPScene* scene, cPlayer* umpire, int call);
    void PlayUmpireCall(cTPScene* scene, int call);
    static void GetDirection(cTPScene* scene, int* distance, int* angle, COORD3 position);

    int GetCrowdDepth(int depth);
    int GetCrowdArea(int depth, int inStands);
    int GetHitKind(COORD3 landing, float azimuth, float elevation, float speed, float peak, int hitType,
                   int leftHanded, int depth);
    int GetHitType(COORD3 landing, int bunt, float elevation, float peak);
    int GetHitDepth(COORD3 landing, int direction);
    void SetOutfielders(COORD3 left, COORD3 center, COORD3 right);
    int GetHitDirection(COORD3 landing, int onGround, float azimuth);
    int GetLandingArea(int obviousFoul, COORD3 landing, int direction, int depth, float azimuth, cTPScene* scene);
    int GetHitStrength(int hitType, int speed);

    bool AddCue(int action, int ticks, int scene);
    bool FindCue(int action, int unused, int* ticks);
    void RemoveCue(int action, int unused);

    int GetCrowdKind(int scene, int kind);

    SoundCue mCues[NUM_SOUND_CUES];
    int mMode;                           // 0x78 the mode of the scenes
    int mLastScene;                      // 0x7C -1 without any
    cTPScene* mScenes[NUM_SOUND_SCENES]; // 0x80
    cAudioAIMixer* mTuning;              // 0x8C the limits between kinds of hits
    // How far the outfielders stand from the plate, in feet.
    float mLeftFielderDepth;             // 0x90
    float mCenterFielderDepth;           // 0x94
    float mRightFielderDepth;            // 0x98
    float mCenterMinYaw;                 // 0x9C center field, in degrees from the first base line
    float mCenterMaxYaw;                 // 0xA0
    float mMiddleMinYaw;                 // 0xA4 up the middle
    float mMiddleMaxYaw;                 // 0xA8
    float mGapMinYaw;                    // 0xAC the outer edges of the gaps beside center field
    float mGapMaxYaw;                    // 0xB0
    int mNumCues;                        // 0xB4
};

#endif

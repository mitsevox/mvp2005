#ifndef COMMON_AI_UMPIRE_UMPIREACTOR_H
#define COMMON_AI_UMPIRE_UMPIREACTOR_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

class cUmpire;
struct AssetTextureKey;

// The places an umpire can stand for: the plate, then the bases.
enum eUmpireIndex {
    kUmpirePlate = 0,
    kUmpireFirst = 1,
    kUmpireSecond = 2,
    kUmpireThird = 3,
    kUmpires = 4
};

// How an umpire stands.
enum eUmpirePose {
    kUmpirePoseCrouch = 14, // bent over the plate for the pitch
    kUmpirePoseStand = 15
};

// The on-field umpire's signal and runner tracking helper. In progress. The actor allocates
// it at 0x801B6690 and transfers its own address to the constructor at 0x801B6698.
class cUmpireMotion {
public:
    cUmpireMotion(cUmpire* umpire);
    ~cUmpireMotion();
    void Reset();
    void Update();
    void StartPitchSignal();
    void StartLiveBallSignal();
    void Signal(COORD3 position, int cue);
    void TrackRunner(cPlayer* runner);
    void ClearTrackedRunner();
    // Puts the umpire on a spot, facing home plate. The last argument is not used.
    void Place(COORD3 position, int);

    int mTracksPlay;            // 0x00 enables the actor's tracked-play update
    cUmpire* mUmpire;           // 0x04 the actor that owns this helper
    cPlayer* mTrackedRunner;    // 0x08 runner already selected for a tag call
    float mRunnerStartTime;     // 0x0C scene time in seconds at that call
};

// The scene's on-field umpire, based on cPlayer. In progress. The allocation at 0x802AE7D4
// and primary table at 0x8065F0E8 identify the object.
class cUmpire : public cPlayer {
public:
    cUmpire(cTPScene* scene, int umpireIndex);
    virtual ~cUmpire();

    virtual void FillTextureKey(AssetTextureKey* key, int slot);
    virtual void ResetPlayer();
    virtual void ClientSlot5();

    // The steps of a game, which the umpire AI passes on.
    virtual void EnterGame();
    virtual void OnBatterChange(cPlayer* batter);
    virtual void StartPlay(cPlayer* batter);
    virtual void EndHalfInning();
    virtual void FinishPlay();

    unsigned char GetUmpireIndex();
    void StartPitchSignal();
    void StartLiveBallSignal();
    void SignalStrike(int swung);
    void SignalBall();
    void SignalDroppedThirdStrike();
    void SignalStrikeout(int swung);
    void SignalFoulOut();
    void SignalWalk();
    void SignalHitByPitch();
    void SignalOutAtBall(COORD3 position);
    void SignalHomeRun();
    void SignalGroundRuleDouble();
    void SignalThrownAway();
    void StopTrackingPlay();
    void TrackBattedBall();
    void TrackFieldUmpireBall();
    void TrackLivePlayActors();
    void FaceRunnerNearSecond();
    // A play at a base, and a tag anywhere. isOut is 1 for an out.
    void SignalOut(COORD3 position, cPlayer* runner, int isClose);
    void SignalSafe(COORD3 position, cPlayer* runner, int isClose);
    // Show a foul ball along one of the lines if it was close.
    void SignalFoulLeft();
    void SignalFoulRight();

private:
    void Init();
    // Walks to a point and turns, or only turns when that is where the umpire is.
    void MoveTo(COORD3 facing, COORD3 destination, int pace);
    int IsBallNearFoulPole();
    // Send the umpire to their place for a batter who bats right-handed (0) or left-handed (1).
    void TakePlace(int leftHanded);
    void TakePlaceAtSecond(int leftHanded);

    float mTrackingDelay;       // 0xB80 frames until the next tracked-play update
    float mCallDelay;           // 0xB84 delay checked by the motion helper
    cUmpireMotion* mMotion;     // 0xB88 owned signal and movement helper
    COORD3 mBallOffset;         // 0xB8C where the ball was from the umpire when they last turned
    ePlayerSlot mWatchedSlot;   // 0xB98 whose path is looked at next
    int mPositionInWay;         // 0xB9C the fielding position of the player coming at the umpire,
                                //       or -1

    friend class cUmpireMotion;
};

// Builds the actions that turn an umpire to a point and have them give a signal.
cPlayerAction* CreateUmpireSignal(cPlayer* umpire, int signal, COORD3 facing);

#endif

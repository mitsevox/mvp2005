#ifndef COMMON_AI_UMPIRE_UMPIREACTOR_H
#define COMMON_AI_UMPIRE_UMPIREACTOR_H

#include "common/ai/player/player.h"

class cUmpire;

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

    int mTracksPlay;            // 0x00 enables the actor's tracked-play update
    cUmpire* mUmpire;           // 0x04 the actor that owns this helper
    cPlayer* mTrackedRunner;    // 0x08 runner already selected for a tag call
    float mRunnerStartTime;     // 0x0C scene time in seconds at that call
};

// The scene's on-field umpire, based on cPlayer. In progress. The allocation at 0x802AE7D4
// and primary table at 0x8065F0E8 identify the object. Its virtual overrides remain unresolved.
class cUmpire : public cPlayer {
public:
    cUmpire(cTPScene* scene, int umpireIndex);
    unsigned char GetUmpireIndex();
    void StartPitchSignal();
    void StartLiveBallSignal();
    void SignalStrike(int alternateCue);
    void SignalBall();
    void SignalDroppedThirdStrike();
    void SignalStrikeout(int alternateCue);
    void SignalFoulOut();
    void SignalWalk();
    void SignalHitByPitch();
    void SignalOutAtBall(COORD3 position);
    void SignalOverWallRulingZero();
    void SignalOverWallRulingOne();
    void SignalOverWallRulingTwo();
    void StopTrackingPlay();
    void TrackBattedBall();
    void TrackFieldUmpireBall();
    void TrackLivePlayActors();

private:
    char mPadB7C[4];            // 0xB7C ownership of the gap before the actor fields is unknown
    float mTrackingDelay;       // 0xB80 frames until the next tracked-play update
    float mCallDelay;           // 0xB84 delay checked by the motion helper
    cUmpireMotion* mMotion;     // 0xB88 owned signal and movement helper
    char mPadB8C[0x14];         // 0xB8C..0xB9F layout beyond the reconstructed methods

    friend class cUmpireMotion;
};

#endif

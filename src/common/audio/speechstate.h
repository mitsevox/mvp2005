#ifndef SPEECHSTATE_H
#define SPEECHSTATE_H

#include "common/ai/physics/ball.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/frontend/fesettings.h"
#include "realcore/realmath.h"

// A runner on the play, the batter included. In progress.
struct PlayRunner {
    cPlayer* mPlayer; // 0x00
    int mUnk4;        // 0x04
    int mBase;        // 0x08
    int mUnkC;        // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14 -1 when the ball is hit
    int mUnk18;       // 0x18
    int mUnk1C;       // 0x1C
    int mUnk20;       // 0x20
};

// An out of the half inning.
struct PlayOut {
    int mKind;         // 0x00 a RunnerOutKind
    cPlayer* mRunner;  // 0x04
    cPlayer* mFielder; // 0x08 or 0
    int mBase;         // 0x0C or -1
    int mClose;        // 0x10 the runner was nearly safe
    int mEasy;         // 0x14 or far from it
};

// One of the last pitches. In progress.
struct ThrownPitch {
    int mPitchout;    // 0x00 thrown as a pitchout
    int mUnk4;        // 0x04
    int mAimedOutside; // 0x08 the target is nine inches or more outside the strike zone
    int mUnkC;        // 0x0C
    COORD2 mTarget;   // 0x10
    COORD2 mTargetFromBatter; // 0x18 the same, turned around for a left-handed batter
    int mType;        // 0x20 the ball's number for the pitch
    int mSpeed;       // 0x24 miles an hour
};

// How a hit is judged. The kinds are named after the limits in the tuning record; the HIT_ prefixes and
// the values that have none there are ours.
enum
{
    HIT_GROUNDER,
    HIT_CHOPPER,
    HIT_BOUNCER,
    HIT_DRIBBLER,
    HIT_ONE_HOPPER,
    HIT_TWO_HOPPER,
    HIT_ROLLER,
    HIT_LINE_DRIVE,
    HIT_WEAK_LINE_DRIVE,
    HIT_SLICE,
    HIT_HOOK,
    HIT_FLY_BALL,
    HIT_BLOOP,
    HIT_HIGH_FLY_BALL,
    HIT_POP_FLY,
    HIT_BUNT,
    HIT_STRAIGHT_BACK
};

// What it is, in fewer words. The names are ours.
enum
{
    HIT_TYPE_GROUND,
    HIT_TYPE_LINE,
    HIT_TYPE_FLY,
    HIT_TYPE_POP_UP,
    HIT_TYPE_BUNT
};

// Which field a hit goes to. The names are ours.
enum
{
    HIT_SIDE_RIGHT,
    HIT_SIDE_CENTER,
    HIT_SIDE_LEFT,
    HIT_SIDE_NONE
};

// The part of the ballpark that a hit comes down in. An obvious foul was foul from the start. The names are
// ours.
enum
{
    LANDING_RIGHT_OBVIOUS_FOUL,
    LANDING_RIGHT_FOUL,
    LANDING_RIGHT_LINE,
    LANDING_RIGHT,
    LANDING_RIGHT_GAP,
    LANDING_CENTER,
    LANDING_LEFT_GAP,
    LANDING_LEFT,
    LANDING_LEFT_LINE,
    LANDING_LEFT_FOUL,
    LANDING_LEFT_OBVIOUS_FOUL,
    LANDING_BEHIND_FOUL,
    LANDING_BEHIND_OBVIOUS_FOUL
};

struct BaseRunner
{
    cPlayer* mPlayer;
    int mUnk4;
};

// What the commentary remembers about the play. It is filled in while the play goes on, and the spoken
// lines are chosen from it. In progress: the name is ours, and most of the layout is unknown.
class PlayState
{
public:
    void SavePitchLocation(const cBallActor* ball);
    void CountBounces(cPlayer* fielder, float time);
    int GetRecordedZone(int zone, int mirrored);
    void ClampLastPitch();
    void GetBatterStrengths(float* power, float* contact);
    int GetPitches(cPitchTables::PitchEntry* entries);
    int FindPitchColumn(int pitch, int playerID);
    float GetPitchRating(int playerID, int pitch);
    int IsOrdinaryPitch(int playerID, int pitch, int speed);
    bool IsLowStarPower(int value);
    int GetPitchTypeMask();
    int GetPitchSpeedMask();
    int GetBatterIntroMask();
    int GetCountBit();
    int GetCountMask();
    int GetGameScoreMask();
    int GetLeadMask();
    int GetRandomBit();
    int GetGameThirdMask();
    int GetGameProgressMask();
    int GetHitDirectionMask();
    int GetInfieldGapMask();
    int GetHitStrengthMask();
    int GetHitSideMask();
    int GetBatContactMask();
    int GetFatigueMask();
    int GetFatigueLevelMask();
    int GetUnreachableHitMask();
    int GetMultiplePlayMask();
    int GetHitKindMask();
    int GetFoulAreaMask();
    int GetInningStateMask();
    int GetPitchLocationMask();
    int GetRunsScoredMask();
    int GetBatterName();
    int GetLineupSpotBit();
    int GetLeadingPitcherName();
    int GetPitcherName();
    int GetSeriesGameMask();
    int GetMatchupMask();
    int GetPitchZoneMask();
    int GetSwingTimingMask();
    int GetScoreComparisonMask();
    int GetOutsMask();
    int GetReachedRunnersMask();
    int GetRunnersMask();
    int GetStrandedRunnersMask();
    int GetTimeOfDayMask();
    int GetMowPatternMask();
    int GetTemperatureMask();
    int GetCloudCoverMask();
    int GetBatterNameNumber();
    int GetPitcherNameNumber();
    int GetAgainstLeftMask();
    int GetAgainstRightMask();
    int GetBetterSideMask();
    int GetContactMask();
    int GetBatterStrengthsMask();
    int GetPitchQualityMask();
    int GetPitcherStrengthsMask();
    int GetPitcherSizeMask();
    int GetGoodPitchCountMask();
    int GetPitchCountMask();
    int GetPitcherHandMask();
    int GetBatterHandMask();
    int GetCheckedSwingMask();
    int GetAimMask();
    int GetAccuracyMask();
    int GetPitcherControlMask();
    int GetStaminaMask();
    int GetInningBit();
    int GetHomeTeamName();
    int GetAwayTeamName();
    int GetBatterHasNameMask();
    int GetFranchiseMask();
    int GetHasNameMask(cPlayer* player);
    int GetPositionMask(cPlayer* player);
    int GetPositionGroupMask(cPlayer* player);
    int GetPlayerName(cPlayer* player);
    int GetFieldingMask(cPlayer* player);
    int GetScoreSituationMask();
    int GetBuntMask();
    int GetHandsMask();
    int GetBattingTeamName();
    int GetInningsLeftMask();
    int GetBatterWalkMilestoneBit();
    int GetPitcherWalkMilestoneBit();
    int GetHitlessInningsMask();
    int GetStarterOutingMask();
    int GetRepeatedPitchMask();
    int GetUnusedBatterMask();
    int GetUnusedRunsMask();
    int GetBallparkMask();
    int GetSpeedMask();
    int GetBuntingMask();
    int GetBatterStrikeoutsMask();
    int GetBatterStrikeoutMilestoneMask();
    int GetAtBatsMask();
    int GetHitsMask();
    int GetBatterHomeRuns();
    int GetBatterRunsBattedIn();
    int GetBatterSingles();
    int GetBatterDoubles();
    int GetBatterTriples();
    int GetBatterSteals();
    int GetBatterRuns();
    int GetBatterWalks();
    int GetBatterHits();
    int GetStrikeoutsPerNine();
    int GetWalksPerNine();
    int GetPitcherWins();
    int GetPitcherLosses();
    int GetPitcherInnings();
    int GetPitcherSeasonStrikeouts();
    int GetOpponentAverage();
    int GetOpponentAverageMask();
    int GetPitcherStrikeoutsMask();
    int GetCyYoungAwards();
    int GetArmAngle();
    int GetReliefAwards();
    int GetYearsInLeague();

    bool IsBunt() const { return mOfferKind >= OFFER_BUNT && mOfferKind <= OFFER_BUNT_OFF_SWING; }

    unsigned char mInning; // 0x000
    unsigned char mHalf;   // 0x001 0 the top of the inning, 1 the bottom
    int mUnk4;             // 0x004
    int mUnk8;             // 0x008
    int mHitlessHalfInnings; // 0x00C half-innings in a row without a hit, -1 after one
    int mUnk10[2];         // 0x010 by side
    int mUnk18[2];         // 0x018 by side; the batters who have come up
    int mErrors[2];        // 0x020 by side
    int mUnk28[2];         // 0x028 by side; walks that force a run in
    int mWalks[2];         // 0x030 by side
    int mUnk38;            // 0x038
    int mUnk3C;            // 0x03C
    int mLead;             // 0x040 how many runs the side at bat is ahead
    int mPlayErrors;       // 0x044 on this play
    int mRunsScored;       // 0x048 on this play
    int mUnk4C;            // 0x04C
    int mStealAttempts;    // 0x050 on this play
    int mSteals;           // 0x054 of them, those that worked
    int mThrows;           // 0x058 by the fielders, on this play
    int mBallSpeed;        // 0x05C miles an hour, of the pitch and then of the hit
    int mUnk60[4];         // 0x060 by base; pitches in a row, as mUnk284
    PlayRunner mRunners[4]; // 0x070 the batter among them
    int mRunnerCount;      // 0x100
    int mRunnersOn;        // 0x104 how many bases have a runner
    int mUnk108;           // 0x108
    int mUnk10C;           // 0x10C
    BaseRunner mBases[4];  // 0x110 who is on the bases, first base first
    cPlayer* mPitcher;     // 0x130
    ThrownPitch mPitches[8]; // 0x134
    int mLastPitch;        // 0x274 an index into the pitches, or -1
    int mUnk278;           // 0x278 counts the pitches
    int mFouls;            // 0x27C
    int mUnk280;           // 0x280
    int mUnk284;           // 0x284
    COORD2 mPitchLocation; // 0x288 how far the pitch missed the strike zone
    int mIsStarter[2];     // 0x290 by side; the pitcher has been in from the start
    // How often the pitcher aimed in the ways that cPitcherAI tells apart, by side.
    int mUnk298[2];        // 0x298
    int mUnk2A0[2];        // 0x2A0
    int mUnk2A8[2];        // 0x2A8
    int mUnk2B0[2];        // 0x2B0
    int mUnk2B8[2];        // 0x2B8
    int mUnk2C0[2];        // 0x2C0
    int mUnk2C8[2];        // 0x2C8
    int mUnk2D0[2];        // 0x2D0
    int mUnk2D8[2];        // 0x2D8
    int mUnk2E0[2];        // 0x2E0
    int mThrownStrikes[2]; // 0x2E8 by side
    int mThrownBalls[2];   // 0x2F0
    int mUnk2F8[2];        // 0x2F8 by side
    int mUnk300[2];        // 0x300 by side
    int mAimedInside[2];   // 0x308 pitches aimed at the strike zone, by the side that throws
    int mPitcherRuns[2];   // 0x310 by side; the runs this pitcher has let in
    int mInningHits[2][3]; // 0x318 by side, over the last three innings, as the next four
    int mInningRuns[2][3]; // 0x330
    int mInningBatters[2][3]; // 0x348
    int mOutgoingRuns;     // 0x360 the runs that the pitcher who was taken out let in, or -1
    int mOutgoingIsStarter; // 0x364 and whether they had started the game
    int mInningBalls[2][3]; // 0x368
    int mInningWalks[2][3]; // 0x380
    int mInningStrikes[2][3]; // 0x398
    cPlayer* mBatter;      // 0x3B0
    int mBattingSide;      // 0x3B4
    int mUnk3B8;           // 0x3B8
    int mUnk3BC;           // 0x3BC the bat met the ball
    float mUnk3C0;         // 0x3C0 when it did
    int mBrokeBat;         // 0x3C4 the hit broke the bat
    float mBatShare;       // 0x3C8 how far along the bat it did, as cBatterSwing keeps it
    int mBalls;            // 0x3CC
    int mStrikes;          // 0x3D0
    int mTwoStrikeFouls;   // 0x3D4
    int mUnk3D8;           // 0x3D8
    int mObviousFoul;      // 0x3DC the ball itself knew at the hit that it would be foul
    int mAtWall;           // 0x3E0 the hit lands close to the wall
    int mCloseToWall;      // 0x3E4 closer still
    int mFair;             // 0x3E8 where the hit lands
    int mUnk3EC;           // 0x3EC the hit goes against the foul pole
    int mUnk3F0;           // 0x3F0 the same, or close to it
    int mUnk3F4;           // 0x3F4 the hit goes further than a line
    int mInStands;         // 0x3F8 it lands in the stands
    int mNearLine;         // 0x3FC it lands beside a line
    int mUnk400;           // 0x400
    int mSwingTiming;      // 0x404 from early to late, as cBatterAI::GetTimingBand gives it
    int mOfferKind;        // 0x408 what the batter offered at the pitch: a cBatterOffer kind
    int mUnk40C;           // 0x40C
    int mUnk410;           // 0x410
    int mUnk414;           // 0x414
    int mUnk418;           // 0x418
    int mUnk41C;           // 0x41C
    float mHitDistance;    // 0x420 in feet
    float mFielderTime;    // 0x424 when a fielder can be there
    COORD3 mLanding;       // 0x428 where the hit comes down
    COORD3 mCatchPoint;    // 0x434 where a fielder can get to it
    unsigned int mFlightTicks;      // 0x440
    int mHitKind;          // 0x444 how it goes, from SceneSounds::GetHitKind
    int mHitType;          // 0x448 on the ground, on a line, high, straight up, or a bunt
    int mHitDepth;         // 0x44C 0 in the infield, to 3 deep in the outfield
    int mCatchDepth;       // 0x450 the same for where the ball will be caught
    int mHitSide;          // 0x454 from right to left field
    int mLandingArea;      // 0x458 between which fielders it lands
    int mHitStrength;      // 0x45C
    cPlayer* mFielder;     // 0x460 who goes for it
    int mUnk464;           // 0x464 the fielder will hardly get there
    COORD3 mUnk468;        // 0x468
    COORD3 mUnk474;        // 0x474
    COORD3 mUnk480;        // 0x480
    PlayOut mPlayOuts[3];  // 0x48C the outs of the half inning
    int mOuts;             // 0x4D4
    int mOutsOnPlay;       // 0x4D8
    int mUnk4DC;           // 0x4DC
    COORD3 mFielders[9];   // 0x4E0 where they stood when the pitch was thrown
    int mCatchable;        // 0x54C a fielder can get to the hit in time
    int mUnk550;           // 0x550 it bounces before the fielder has it
    int mUnk554;           // 0x554
};

#endif

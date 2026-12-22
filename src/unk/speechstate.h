#ifndef UNK_SPEECHSTATE_H
#define UNK_SPEECHSTATE_H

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
    char mPad14[0x10];
};

// One of the last pitches. In progress.
struct ThrownPitch {
    char mPad00[0x20];
    int mType;        // 0x20
    int mSpeed;       // 0x24 miles an hour
};

// What the commentary remembers about the play. It is filled in while the play goes on, and the spoken
// lines are chosen from it. In progress: the name is ours, and most of the layout is unknown.
class PlayState
{
public:
    void SavePitchLocation(const cBallActor* ball);
    int Unk8001CD94(int zone, int mirrored);
    void ClampLastPitch();
    void GetBatterStrengths(float* power, float* contact);
    int GetPitches(cPitcherAIUnk38::PitchEntry* entries);
    int FindPitchColumn(int pitch, int playerID);
    float GetPitchRating(int playerID, int pitch);
    int IsOrdinaryPitch(int playerID, int pitch, int speed);
    bool Unk8001D204(int value);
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
    int Unk8001D75C();
    int GetHitSideMask();
    int Unk8001D7D0();
    int GetFatigueMask();
    int Unk8001D850();
    int GetUnreachableHitMask();
    int GetMultiplePlayMask();
    int GetLandingAreaMask();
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
    int Unk8001DDD8();
    int GetScoreComparisonMask();
    int GetOutsMask();
    int GetReachedRunnersMask();
    int GetRunnersMask();
    int GetStrandedRunnersMask();
    int GetTimeOfDayMask();
    int GetMowPatternMask();
    int GetTemperatureMask();
    int GetCloudCoverMask();
    int Unk8001E2EC();
    int Unk8001E31C();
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
    int Unk8001F764();
    int Unk8001F788();
    int GetRepeatedPitchMask();
    int Unk8001F904();
    int Unk8001F90C();
    int GetBallparkMask();
    int GetSpeedMask();
    int GetBuntingMask();
    int GetBatterStrikeoutsMask();
    int GetBatterStrikeoutMilestoneMask();
    int GetAtBatsMask();
    int GetHitsMask();
    int Unk8001FA90();
    int Unk8001FAC4();
    int Unk8001FAF8();
    int Unk8001FB2C();
    int Unk8001FB60();
    int Unk8001FB94();
    int Unk8001FBC4();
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

    unsigned char mInning; // 0x000
    unsigned char mHalf;   // 0x001 0 the top of the inning, 1 the bottom
    char mPad002[0xA];
    int mUnkC;             // 0x00C
    char mPad010[0x2C];
    int mUnk3C;            // 0x03C
    char mPad040[8];
    int mRunsScored;       // 0x048 on this play
    char mPad04C[0x14];
    int mUnk60;            // 0x060 pitches in a row, as the next two and mUnk284
    int mUnk64;            // 0x064
    int mUnk68;            // 0x068
    char mPad06C[4];
    PlayRunner mRunners[4]; // 0x070 the batter among them
    int mRunnerCount;      // 0x100
    int mUnk104;           // 0x104
    char mPad108[8];
    cPlayer* mRunnerOnFirst;  // 0x110
    char mPad114[4];
    cPlayer* mRunnerOnSecond; // 0x118
    char mPad11C[4];
    cPlayer* mRunnerOnThird;  // 0x120
    char mPad124[0xC];
    cPlayer* mPitcher;     // 0x130
    ThrownPitch mPitches[8]; // 0x134
    int mLastPitch;        // 0x274 an index into the pitches, or -1
    char mPad278[0xC];
    int mUnk284;           // 0x284
    COORD2 mPitchLocation; // 0x288 how far the pitch missed the strike zone
    int mUnk290[2];        // 0x290 by side
    char mPad298[0x60];
    int mUnk2F8[2];        // 0x2F8 by side
    char mPad300[0x18];
    int mInningHits[2][3]; // 0x318 by side, over the last three innings, as the next four
    char mPad330[0x18];
    int mInningBatters[2][3]; // 0x348
    int mUnk360;           // 0x360
    int mUnk364;           // 0x364
    int mInningBalls[2][3]; // 0x368
    int mInningWalks[2][3]; // 0x380
    int mInningStrikes[2][3]; // 0x398
    cPlayer* mBatter;      // 0x3B0
    int mBattingSide;      // 0x3B4
    int mUnk3B8;           // 0x3B8
    char mPad3BC[8];
    int mUnk3C4;           // 0x3C4
    float mUnk3C8;         // 0x3C8
    int mBalls;            // 0x3CC
    int mStrikes;          // 0x3D0
    char mPad3D4[0xC];
    int mUnk3E0;           // 0x3E0
    int mUnk3E4;           // 0x3E4
    char mPad3E8[0x10];
    int mUnk3F8;           // 0x3F8
    char mPad3FC[4];
    int mUnk400;           // 0x400
    int mUnk404;           // 0x404
    int mUnk408;           // 0x408 the batter swung when it is from 4 to 7
    int mUnk40C;           // 0x40C
    int mUnk410;           // 0x410
    char mPad414[0x30];
    int mLandingArea;      // 0x444
    int mUnk448;           // 0x448
    int mHitDistance;      // 0x44C
    int mUnk450;           // 0x450
    int mHitSide;          // 0x454
    int mHitKind;          // 0x458
    int mUnk45C;           // 0x45C
    char mPad460[8];
    COORD3 mUnk468;        // 0x468
    COORD3 mUnk474;        // 0x474
    COORD3 mUnk480;        // 0x480
    char mPad48C[0x48];
    int mOuts;             // 0x4D4
};

#endif

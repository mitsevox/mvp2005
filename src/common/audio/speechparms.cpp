// Turns what the game knows into the parameters of the spoken lines. A line's recordings are chosen by
// bit masks, so most of these return a mask with one bit for each case the recordings tell apart. The
// file's name is ours.
#include "common/audio/speechparms.h"

#include "spch/spch.h"
#include "common/audio/audio.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/audio/speechstate.h"

#include <math.h>

// Turns degrees into radians.
#define DEGREES(angle) ((angle) * (3.14159265358979323846f / 180.0f))

// What the lines have said about one subject, as bits. What a line says counts from the next line on.
struct SaidBits {
    int mSaid;
    int mSaidNow;
};

// What the lines have said so far: the value that each parameter had in the last line that used it, and what goes
// with it.
class cParameterHistory {
public:
    static int sLastValues[18];
    static SaidBits sParameter13;
    static SaidBits sParameter17;
    static SaidBits sParameter18;
    static int sLinesWithParameter7;
    static int sLinesWithParameter8;
    static int sLastEvent; // The event of the last sample that the speech library asked for.
};

int cParameterHistory::sLastValues[18];
SaidBits cParameterHistory::sParameter13;
SaidBits cParameterHistory::sParameter17;
SaidBits cParameterHistory::sParameter18;
int cParameterHistory::sLinesWithParameter7;
int cParameterHistory::sLinesWithParameter8;
int cParameterHistory::sLastEvent;

float gFirstBasemanAngle = 0.0f;
float gSecondBasemanAngle = 0.0f;
float gThirdBasemanAngle = 0.0f;
float gShortstopAngle = 0.0f;

// The bases, the mound and the plate, in feet.
static const COORD3 kFirstBasePoint = Scale(kBasePositions[0], 1.0f / 12.0f);
static const COORD3 kSecondBasePoint = Scale(kBasePositions[1], 1.0f / 12.0f);
static const COORD3 kThirdBasePoint = Scale(kBasePositions[2], 1.0f / 12.0f);
static const COORD3 kMoundPoint = Scale(kMoundPosition, 1.0f / 12.0f);
static const COORD3 kHomePlatePoint = Scale(kBasePositions[3], 1.0f / 12.0f);

// How far each of them is from the corner of the field behind the plate, how near to it a ball counts as being
// at it, and the two added up. A radius is what an angle of 5 degrees covers from there, 3 for second base.
// Nothing reads the distances or the sums, and the last one adds the radius of first base.
static const float kMoundDistance = Length(kMoundPoint);
static const float kMoundRadius = kMoundDistance * tanf(DEGREES(5.0f));
static const float kMoundFarSide = kMoundDistance + kMoundRadius;
static const float kFirstBaseDistance = Length(kFirstBasePoint);
static const float kBaseRadius = kFirstBaseDistance * tanf(DEGREES(5.0f));
static const float kFirstBaseFarSide = kFirstBaseDistance + kBaseRadius;
static const float kSecondBaseDistance = Length(kSecondBasePoint);
static const float kSecondBaseRadius = kSecondBaseDistance * tanf(DEGREES(3.0f));
static const float kSecondBaseFarSide = kSecondBaseDistance + kBaseRadius;

// Whether there is a runner here who the play has not cleared.
inline bool IsOnBase(const cPlayer* runner)
{
    return runner ? runner->HasNoFlag04_2() : 0;
}

// The bit of each count, by the balls and the strikes.
static const int gCountBits[4][3] = {
    {0x1, 0x2, 0x4},
    {0x8, 0x10, 0x20},
    {0x40, 0x80, 0x100},
    {0x200, 0x400, 0x800},
};

// The runners on base, by whether first, second and third have one.
static const int gRunnerMasks[2][2][2] = {
    {{0x80, 0x4404}, {0x4402, 0xE820}},
    {{0x4401, 0x6810}, {0x6808, 0x7040}},
};

// A bit for each way that the bases can be taken: by whether first, second and third base are.
static const int kBasesTakenMasks[2][2][2] = {
    {{0x1, 0x82}, {0x42, 0x204}},
    {{0x12, 0x104}, {0x24, 0x408}},
};

// One bit for each kind of hit. The kinds with 0 have none.
static const int gHitKindMasks[17] = {
    0x1,    // HIT_GROUNDER
    0x20,   // HIT_CHOPPER
    0x40,   // HIT_BOUNCER
    0x80,   // HIT_DRIBBLER
    0x800,  // HIT_ONE_HOPPER
    0x2000, // HIT_TWO_HOPPER
    0x1000, // HIT_ROLLER
    0x2,    // HIT_LINE_DRIVE
    0x0,    // HIT_WEAK_LINE_DRIVE
    0x100,  // HIT_SLICE
    0x200,  // HIT_HOOK
    0x4,    // HIT_FLY_BALL
    0x10,   // HIT_BLOOP
    0x400,  // HIT_HIGH_FLY_BALL
    0x8,    // HIT_POP_FLY
    0x0,    // HIT_BUNT
    0x0,    // HIT_STRAIGHT_BACK
};

// The first is the depth of the infield in feet. Nothing reads the others: they rise like distances in
// feet, then like angles.
static const float gFieldLimits[] = {
    135.0f,
    220.0f, 270.0f, 350.0f, 370.0f, 380.0f,
    DEGREES(3.0f), DEGREES(15.0f), DEGREES(30.0f), DEGREES(40.0f), DEGREES(50.0f), DEGREES(60.0f),
    DEGREES(75.0f), DEGREES(87.0f), DEGREES(90.0f),
};

// The float is taken to the nearest whole number, and a half goes down.
int RoundToInt(float value)
{
    int result = (int)value;
    if (value - result > 0.5f) {
        result++;
    }
    return result;
}

// An average such as .275 is spoken as the number 275.
int RoundAverage(float average)
{
    return RoundToInt(average * 1000.0f);
}

// The recordings of a player's name have numbers from 0. The ids from 20000 on are the ones moved up.
int GetNameNumber(int id)
{
    if (id >= 20000) {
        id -= 20000;
    }
    return id;
}

// One bit for each count of balls and strikes, and none once the batter is out or walks.
int CountToBit(int balls, int strikes)
{
    if (balls <= 3 && strikes < *gStrikesForOut) {
        return gCountBits[balls][strikes];
    }
    return 0;
}

// The same, with bits below them for two strikes, two balls and three balls.
int CountToMask(int balls, int strikes)
{
    int mask = 0;
    if (strikes <= 2) {
        mask = 1 << (balls * 3 + strikes + 3);
        if (balls == 2) {
            mask |= 2;
        } else if (balls == 3) {
            mask |= 4;
        }
        if (strikes == 2) {
            mask |= 1;
        }
    }
    return mask;
}

// Up to 30 wins in a row.
int WinsInRowToMask(int wins)
{
    int mask = 0;
    if (wins >= 1 && wins <= 30) {
        mask = 1 << (wins - 1);
    }
    return mask;
}

// Bit 10 stands for more than 27 home runs, so the numbers above 10 have moved up by one.
int HomeRunsToMask(int homeRuns)
{
    int mask = 0;
    if (homeRuns > 27) {
        mask = 0x400;
    } else if (homeRuns > 10) {
        mask = 1 << homeRuns;
    } else if (homeRuns > 0) {
        mask = 1 << (homeRuns - 1);
    }
    return mask;
}

// The numbers of home runs in a season that are worth a word.
int HomeRunMilestoneToMask(int homeRuns)
{
    int mask = 0;
    if (homeRuns == 20) {
        mask = 1;
    } else if (homeRuns == 30) {
        mask = 2;
    } else if (homeRuns == 40) {
        mask = 4;
    } else if (homeRuns == 50) {
        mask = 8;
    } else if (homeRuns == 60) {
        mask = 0x10;
    } else if (homeRuns == 70) {
        mask = 0x20;
    } else if (homeRuns == 73) {
        mask = 0x40;
    } else if (homeRuns == 74) {
        mask = 0x80;
    }
    return mask;
}

// Up to nine stolen bases.
int StolenBasesToMask(int bases)
{
    int mask = 0;
    if (bases <= 9) {
        mask = 1 << (bases - 1);
    }
    return mask;
}

// From two to ten batters hit by a pitch.
int HitBattersToMask(int hitBatters)
{
    int mask = 0;
    if (hitBatters >= 2 && hitBatters <= 10) {
        mask = 1 << (hitBatters - 2);
    }
    return mask;
}

// The numbers of hit batters that are worth a word.
int HitBatterMilestoneToMask(int hitBatters)
{
    if (hitBatters == 25) {
        return 1;
    }
    if (hitBatters == 50) {
        return 2;
    }
    if (hitBatters == 51) {
        return 4;
    }
    return 0;
}

// Three to seven runs batted in have bits of their own when the second number is 2.
int RbisToMask(int rbis, int kind)
{
    int mask = 0;
    if (kind == 2 && rbis > 2 && rbis <= 7) {
        mask = 1 << (rbis + 11);
    } else if (rbis > 15) {
        mask = 0x400;
    } else if (rbis > 13) {
        mask = 1 << (rbis + 5);
    } else if (rbis > 10) {
        mask = 1 << rbis;
    } else if (rbis > 0) {
        mask = 1 << (rbis - 1);
    }
    return mask;
}

// The numbers of runs batted in in a season that are worth a word.
int RbiMilestoneToMask(int rbis)
{
    int mask = 0;
    if (rbis == 100) {
        mask = 1;
    } else if (rbis == 150) {
        mask = 2;
    } else if (rbis == 175) {
        mask = 4;
    } else if (rbis == 190) {
        mask = 8;
    } else if (rbis == 191) {
        mask = 0x10;
    }
    return mask;
}

// Up to 14 at-bats. No at-bat yet has the bit above them.
int AtBatsToMask(float atBats)
{
    int count = RoundToInt(atBats);
    int mask = 0;
    if (count == 0) {
        mask = 0x4000;
    } else if (count <= 14) {
        mask = 1 << (count - 1);
    }
    return mask;
}

// Bit 0 is no hit, and the last one is more than 14.
int HitsToMask(float hits)
{
    int count = RoundToInt(hits);
    int mask = 0;
    if (count > 14) {
        mask = 0x8000;
    } else {
        mask = 1 << count;
    }
    return mask;
}

// How often the batter has struck out, up to ten times.
int BatterStrikeoutsToMask(int strikeouts)
{
    int mask = 0;
    if (strikeouts >= 1 && strikeouts <= 10) {
        mask = 1 << (strikeouts - 1);
    }
    return mask;
}

// How many batters the pitcher has struck out. More than 21 have a bit in common.
int PitcherStrikeoutsToMask(unsigned int strikeouts)
{
    int mask = 0;
    if (strikeouts >= 1 && strikeouts <= 25) {
        mask = 1 << (strikeouts - 1);
        if (strikeouts > 21) {
            mask |= 0x2000000;
        }
    }
    return mask;
}

// The batter's 100th strikeout.
int StrikeoutMilestoneToMask(int strikeouts)
{
    return strikeouts == 100;
}

// Up to four runs score on one play.
int RunsScoredToMask(int runs)
{
    int mask = 0;
    if (runs >= 1 && runs <= 4) {
        mask = 1 << (runs - 1);
    }
    return mask;
}

// How far a home run went, in feet. Below 400 feet nobody mentions it.
int HomeRunDistanceToMask(int feet)
{
    int mask = 0;
    if (feet > 399) {
        if (feet <= 425) {
            mask = 1;
        } else if (feet <= 450) {
            mask = 0x200;
        } else if (feet <= 475) {
            mask = 2;
        } else if (feet <= 500) {
            mask = 4;
        } else if (feet <= 510) {
            mask = 0x40008;
        } else if (feet <= 515) {
            mask = 0x40400;
        } else if (feet <= 520) {
            mask = 0x10;
        } else if (feet <= 530) {
            mask = 0x800;
        } else if (feet <= 540) {
            mask = 0x20;
        } else if (feet <= 550) {
            mask = 0x40;
        } else if (feet <= 560) {
            mask = 0x80;
        } else if (feet <= 570) {
            mask = 0x1000;
        } else if (feet <= 580) {
            mask = 0x2000;
        } else if (feet <= 590) {
            mask = 0x4000;
        } else if (feet <= 600) {
            mask = 0x8000;
        } else {
            mask = 0x100;
        }
    }
    return mask;
}

// Whether the pitcher has allowed more than one home run.
int SeveralHomeRunsToMask(unsigned int value)
{
    return value > 1 ? 1 : 2;
}

// How the ball was hit, as SceneSounds::GetHitKind has it. Some kinds also count as a wider one.
int HitKindToMask(int kind)
{
    int mask = 0;
    if (kind >= 0 && kind <= 16) {
        mask = gHitKindMasks[kind];
        if (mask == 0x10) {
            mask = 0x14;
        } else if (mask == 0x2000 || mask == 0x800) {
            mask |= 1;
        } else if (mask == 0x100 || mask == 0x200) {
            mask |= 2;
        } else if (kind == HIT_WEAK_LINE_DRIVE) {
            mask = 3;
        }
    }
    return mask;
}

// The batter means to bunt, or already has the bat out. One bit says why: to move a runner
// over, to bring the runner on third home, or to get on base.
int BuntToMask(const PlayState* play)
{
    int mask = 0;
    if (play->mPitcher->mScene->mUnk700->mUnk3A4->GetOfferKind() == OFFER_BUNT_OFF_SWING) {
        mask |= 8;
    } else {
        mask |= 0x10;
    }
    if (play->mRunnersOn == 0 || (play->mRunnersOn == 1 && play->mBases[1].mPlayer != 0)) {
        mask |= 4;
    } else if (play->mBases[2].mPlayer != 0) {
        mask |= 2;
    } else {
        mask |= 1;
    }
    return mask;
}

// How the fielders have moved: only what is different from before gets a bit. A shift against a batter
// who pulls the ball or slaps it counts when the infield and the outfield both make it.
int PositioningToMask(const SpeechDetails::Defense* defense, bool skipDoublePlay)
{
    int mask = 0;
    if (defense->mOverride != defense->mOldOverride && defense->mOldOverride != kOverrideUnset) {
        switch (defense->mOverride) {
        case kOverrideGuardLines:
        case kOverrideGuardLines + 1:
            mask |= 0x10;
            break;
        }
    }
    if (defense->mInfield != defense->mOldInfield && defense->mOldInfield != kInfieldUnset) {
        switch (defense->mInfield) {
        case kInfieldIn:
            mask |= 0x80;
            break;
        case kInfieldDoublePlay:
        case kInfieldDoublePlay + 1:
            if (!skipDoublePlay) {
                mask |= 8;
            }
            break;
        case kInfieldSlapHitter:
        case kInfieldSlapHitter + 1:
            if (defense->mOutfield == kOutfieldSlapHitter || defense->mOutfield == kOutfieldSlapHitter + 1) {
                mask |= 0x10000;
            }
            break;
        case kInfieldPullHitter:
        case kInfieldPullHitter + 1:
            if (defense->mOutfield == kOutfieldPullHitter || defense->mOutfield == kOutfieldPullHitter + 1) {
                mask |= 0x8000;
            }
            break;
        case kInfieldExtremeShift:
            mask |= 0x20;
            break;
        case kInfieldExtremeShift + 1:
            mask |= 0x40;
            break;
        }
    }
    if (defense->mOutfield != defense->mOldOutfield && defense->mOldOutfield != kOutfieldUnset) {
        switch (defense->mOutfield) {
        case kOutfieldIn:
            mask |= 0x800;
            break;
        case kOutfieldSlapHitter:
        case kOutfieldSlapHitter + 1:
            if (defense->mInfield == kInfieldSlapHitter || defense->mInfield == kInfieldSlapHitter + 1) {
                mask |= 0x10000;
            }
            break;
        case kOutfieldPullHitter:
        case kOutfieldPullHitter + 1:
            if (defense->mInfield == kInfieldPullHitter || defense->mInfield == kInfieldPullHitter + 1) {
                mask |= 0x8000;
            }
            break;
        case kOutfieldExtremeShift:
            mask |= 0x200;
            break;
        case kOutfieldExtremeShift + 1:
            mask |= 0x400;
            break;
        }
    }
    return mask;
}

// Whether a hit was pulled or went the other way. The sides are the field's, so it goes by the hand.
int HitSideToMask(int side, int hand)
{
    int mask = 0;
    switch (side) {
    case 2:
        mask = hand == 1 ? 2 : 1;
        break;
    case 0:
        mask = hand == 1 ? 1 : 2;
        break;
    }
    return mask;
}

// Whether the ball was hit hard or weakly. In between there is nothing to say.
int HitStrengthToMask(int strength)
{
    int mask = 0;
    if (strength == 2) {
        mask = 1;
    } else if (strength == 0) {
        mask = 2;
    }
    return mask;
}

// Bit 0 is the left hand.
int HandToMask(int hand)
{
    return hand == 1 ? 1 : 2;
}

// A swing that was too early or too late has a line of its own, one that was in time has none.
int SwingTimingToMask(int value)
{
    switch (value) {
    case 0:
        return 1;
    case 2:
        return 2;
    }
    return 0;
}

// Most pitches have a bit of their own and one that they share with the pitches like them.
int PitchTypeToMask(int pitch)
{
    int mask = 0;
    switch (pitch) {
    case 15:
        mask = 0x20002;
        break;
    case 8:
        mask = 0x40002;
        break;
    case 9:
        mask = 0x400;
        break;
    case 1:
        mask = 0x80;
        break;
    case 5:
        mask = 0x240;
        break;
    case 3:
        mask = 0x10;
        break;
    case 6:
        mask = 0x204;
        break;
    case 2:
        mask = 0x201;
        break;
    case 4:
        mask = 0x208;
        break;
    case 7:
        mask = 0x220;
        break;
    case 11:
        mask = 0x300;
        break;
    case 12:
        mask = 0x10000;
        break;
    case 13:
        mask = 0x8000;
        break;
    case 14:
        mask = 0xA00;
        break;
    case 10:
        mask = 0x1000;
        break;
    }
    return mask;
}

// How many good pitches the pitcher has, up to four.
int GoodPitchCountToMask(int pitches)
{
    int mask = 0;
    if (pitches >= 1 && pitches <= 4) {
        mask = 1 << (pitches - 1);
    }
    return mask;
}

// How many kinds of pitch the pitcher throws, up to five. Four and five have a bit in common.
int PitchCountToMask(int pitches)
{
    int mask = 0;
    if (pitches >= 1 && pitches <= 5) {
        mask = 1 << (pitches - 1);
        if (pitches >= 4 && pitches <= 5) {
            mask |= 0x20;
        }
    }
    return mask;
}

// Whether a team, numbered 0 and 1 or 3 and 4, has more runs than the team it plays.
bool IsTeamAhead(int team, const PlayState* play)
{
    cBackend* game = play->mPitcher->mScene->mBackend;
    int other = cBackend::GetOtherSide(team);
    int runs = game->mGame.mState->GetTeam(team)->GetRuns();
    int otherRuns = game->mGame.mState->GetTeam(other)->GetRuns();
    return runs > otherRuns;
}

// Whether both teams have the same number of runs.
bool IsScoreTied(const PlayState* play)
{
    cBackend* game = play->mPitcher->mScene->mBackend;
    int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    return homeRuns == awayRuns;
}

// Whether the game is played in the major leagues.
bool IsMajorLeagueGame(const cBackend* game)
{
    return game->mConditions->mLevel == 0;
}

// A bit for each case from 0 to 2.
int CaseToMask(int value)
{
    if (value == 0) {
        return 1;
    }
    if (value == 1) {
        return 2;
    }
    if (value == 2) {
        return 4;
    }
    return 0;
}

// Where the pitch crossed the plate, seen from the batter's side of it: inside or outside, high or
// low, near the middle and right down the middle.
int PitchLocationToMask(float x, float y, int hand)
{
    int mask = 0;
    if (hand == 0) {
        if (x > 0.0f) {
            mask |= 4;
            if (y > 0.0f) {
                mask |= 0x40;
            } else if (y < 0.0f) {
                mask |= 0x80;
            }
        } else if (x < 0.0f) {
            mask |= 8;
            if (y > 0.0f) {
                mask |= 0x10;
            } else if (y < 0.0f) {
                mask |= 0x20;
            }
        }
    } else {
        if (x < 0.0f) {
            mask |= 4;
            if (y > 0.0f) {
                mask |= 0x40;
            } else if (y < 0.0f) {
                mask |= 0x80;
            }
        } else if (x > 0.0f) {
            mask |= 8;
            if (y > 0.0f) {
                mask |= 0x10;
            } else if (y < 0.0f) {
                mask |= 0x20;
            }
        }
    }
    if (Abs(y) < 0.1f && Abs(x) < 0.1f && !(Abs(y) < 0.1f && x == 0.0f)) {
        mask |= 0x400;
    }
    if (Abs(y) < 0.3f && Abs(x) < 0.3f) {
        mask |= 0x100;
    } else {
        mask |= 0x200;
    }
    if (y > 0.0f) {
        mask |= 1;
    } else if (y < 0.0f) {
        mask |= 2;
    }
    return mask;
}

// Which of the three bases have a runner. A runner who is already out does not count.
int RunnersToMask(cPlayer* first, cPlayer* second, cPlayer* third)
{
    bool onFirst = IsOnBase(first);
    bool onSecond = IsOnBase(second);
    bool onThird = IsOnBase(third);
    return gRunnerMasks[onFirst][onSecond][onThird];
}

// The fielding positions, the batter among them. The infielders share one bit and the outfielders
// another.
int PositionToMask(int position)
{
    int mask = 0;
    switch (position) {
    case POSITION_PITCHER:
        mask = 0x24001;
        break;
    case POSITION_CATCHER:
        mask = 0x20002;
        break;
    case POSITION_FIRST_BASE:
        mask = 0x24004;
        break;
    case POSITION_SECOND_BASE:
        mask = 0x24008;
        break;
    case POSITION_THIRD_BASE:
        mask = 0x24020;
        break;
    case POSITION_SHORTSTOP:
        mask = 0x24010;
        break;
    case POSITION_LEFT_FIELD:
        mask = 0x28100;
        break;
    case POSITION_CENTER_FIELD:
        mask = 0x28080;
        break;
    case POSITION_RIGHT_FIELD:
        mask = 0x28040;
        break;
    case POSITION_DESIGNATED_HITTER:
        mask = 0x200;
        break;
    }
    return mask;
}

// Which part of the strike zone the pitch went through. Balls and strikes that the batter did not
// swing at have more to say about the corners.
int PitchZoneToMask(int zone, bool taken, bool unknown)
{
    int mask = 0;
    if (unknown) {
        return 0;
    }
    switch (zone) {
    case 0:
        mask = 4;
        break;
    case 1:
        mask = 0x44;
        break;
    case 2:
        mask = 0x104;
        break;
    case 3:
        mask = 1;
        break;
    case 4:
        mask = 0x10;
        break;
    case 5:
        mask = 8;
        break;
    case 6:
        mask = 2;
        break;
    case 7:
        mask = 0x22;
        break;
    case 8:
        mask = 0x82;
        break;
    }
    if (taken) {
        mask |= 0x18000;
        switch (zone) {
        case 1:
            mask |= 0x1800;
            break;
        case 2:
            mask |= 0x6000;
            break;
        case 7:
            mask |= 0xA00;
            break;
        case 8:
            mask |= 0x4400;
            break;
        }
    }
    return mask;
}

// Fewer than two outs have a bit in common.
int OutsToMask(int outs)
{
    int mask = 0;
    if (outs == 0) {
        mask = 8;
    } else if (outs >= 1 && outs <= 3) {
        mask = 1 << (outs - 1);
    }
    if (outs >= 0 && outs <= 1) {
        mask |= 0x10;
    }
    return mask;
}

// Day, evening and night.
int TimeOfDayToMask(int timeOfDay)
{
    int mask = 0;
    switch (timeOfDay) {
    case 0:
        mask = 1;
        break;
    case 1:
        mask = 4;
        break;
    case 2:
        mask = 2;
        break;
    }
    return mask;
}

// Who plays whom, for the line that introduces the game: two clubs of one league or of two, and
// which round of the playoffs it is.
int MatchupToMask(const cBackend* game)
{
    cInGameTeam* home = game->mGame.mState->GetTeam(TEAM_HOME);
    cInGameTeam* away = game->mGame.mState->GetTeam(TEAM_AWAY);
    int mask = 0;
    int homeLeague = home->mTeamInfo.ReadInt(0, 0);
    int awayLeague = away->mTeamInfo.ReadInt(0, 0);
    bool isMajors = game->mConditions->mLevel == 0;
    bool isTripleA = game->mConditions->mLevel == 1;
    bool isDoubleA = game->mConditions->mLevel == 2;
    bool isSingleA = game->mConditions->mLevel == 3;
    if (!cFESettings::Get()->IsTournament()) {
        if (isMajors) {
            if (homeLeague == 1 && awayLeague == 1) {
                mask = 0x200;
            } else if (homeLeague == 0 && awayLeague == 0) {
                mask = 0x100;
            } else {
                mask = 0x400;
            }
        } else if (isTripleA) {
            if (homeLeague == 2 && awayLeague == 2) {
                mask = 0x1000000;
            } else if (homeLeague == 3 && awayLeague == 3) {
                mask = 0x4000000;
            } else {
                mask = 0x400;
            }
            mask |= 0x20000;
        } else if (isDoubleA) {
            if (homeLeague == 4 && awayLeague == 4) {
                mask = 0x400000;
            } else if (homeLeague == 6 && awayLeague == 6) {
                mask = 0x10000000;
            } else {
                mask = 0x400;
            }
            mask |= 0x10000;
        } else if (isSingleA) {
            mask = 0x20000000;
        } else {
            mask = 0x1000;
        }
    } else {
        mask = 0x800;
    }
    if (cFESettings::Get()->IsFranchise() == true) {
        int allStarGame = game->IsSeasonAllStarGame();
        cFESeries series = cFESettings::Get()->mSeries;
        switch (series.mRound) {
        case -1:
            if (allStarGame == 1) {
                mask = 1;
            }
            break;
        case 0:
            mask = 0x4000;
            if (isMajors) {
                if (homeLeague == 1 && awayLeague == 1) {
                    mask |= 0x80;
                } else if (homeLeague == 0 && awayLeague == 0) {
                    mask |= 0x40;
                }
            }
            break;
        case 1:
            mask = 0x4000;
            if (isMajors) {
                if (homeLeague == 1 && awayLeague == 1) {
                    mask |= 0x2020;
                } else if (homeLeague == 0 && awayLeague == 0) {
                    mask |= 0x2010;
                }
            }
            break;
        case 2:
            mask = 0x4000;
            if (isMajors) {
                mask |= 2;
                if (series.mLength - 1 == series.mWins[0] + series.mWins[1]) {
                    mask |= 0x8000;
                }
            }
            break;
        }
    } else if (cFESettings::Get()->IsPlayNow()) {
        mask = 0x1000;
    }
    if (home->mRecord.mKey == away->mRecord.mKey) {
        mask = 0x1000;
    }
    if (game->mConditions->mUnk1C == 0) {
        mask = 0x200000;
    } else if (game->mConditions->mUnk1C == 1) {
        mask = 0x800000;
    }
    return mask;
}

// Which game of a playoff series it is, and which round. Outside the major leagues only the
// championship series and the World Series have lines.
int SeriesGameToMask(int, int, int, const cBackend* game)
{
    int mask = 0;
    int round = -1;
    int number = 0;
    if (cFESettings::Get()->IsFranchise() == true) {
        cFESeries series = cFESettings::Get()->mSeries;
        round = series.mRound;
        number = series.mWins[0] + series.mWins[1] + 1;
    }
    if ((IsMajorLeagueGame(game) && round == 0) || round == 1 || round == 2) {
        switch (number) {
        case 1:
            mask = 0x20;
            break;
        case 2:
            mask = 0x40;
            break;
        case 3:
            mask = 1;
            break;
        case 4:
            mask = 2;
            break;
        case 5:
            mask = 4;
            break;
        case 6:
            mask = 8;
            break;
        case 7:
            mask = 0x10;
            break;
        }
        switch (round) {
        case 0:
            mask |= 0x100;
            break;
        case 1:
            mask |= 0x200;
            break;
        case 2:
            mask |= 0x80;
            break;
        }
    }
    return mask;
}

// How fast a throw is, in three steps.
int ThrowSpeedToMask(int speed)
{
    if (speed > 79) {
        return 1;
    }
    if (speed > 54) {
        return 2;
    }
    if (speed > 29) {
        return 4;
    }
    return 0;
}

// The base, the mound or the plate that a point is at. The points are in feet.
int BaseAreaToMask(const COORD3& point)
{
    int mask = 0;
    float distance = Length(point);
    if (distance <= gFieldLimits[0] && point.z > -kBaseRadius && point.x > -kBaseRadius) {
        if (Length(Subtract(point, kFirstBasePoint)) <= kBaseRadius) {
            mask = 1;
        } else if (Length(Subtract(point, kThirdBasePoint)) <= kBaseRadius) {
            mask = 4;
        } else if (Length(Subtract(point, kSecondBasePoint)) <= kSecondBaseRadius) {
            mask = 2;
        } else if (Length(Subtract(point, kMoundPoint)) <= kMoundRadius) {
            mask = 0x20;
        } else if (Length(Subtract(point, kHomePlatePoint)) <= 9.0f) {
            mask = 8;
        }
    }
    return mask;
}

// The areas in foul ground where a ball lands, split by how far it went.
int FoulAreaToMask(int area, int depth, int unknown)
{
    int mask = 0;
    switch (area) {
    case 0:
    case 3:
        mask = 0x8001;
        if (depth == 0) {
            mask = 0x8008001;
        }
        break;
    case 1:
        mask = 0x1008001;
        if (depth == 0) {
            mask = 0x9008001;
        } else if (depth == 1 || depth == 2) {
            mask = 0x100C001;
        } else if (depth == 3) {
            mask = 0x1008081;
        }
        break;
    case 9:
        mask = 0x800101;
        if (depth == 0) {
            mask = 0x4800101;
        } else if (depth == 1 || depth == 2) {
            mask = 0x802101;
        } else if (depth == 3) {
            mask = 0x800141;
        }
        break;
    case 7:
    case 10:
        mask = 0x101;
        if (depth == 0) {
            mask = 0x4000101;
        }
        break;
    case 11:
        mask = 0xB;
        break;
    case 12:
        mask = 3;
        break;
    case 8:
        mask = 0x4000101;
        break;
    case 2:
        mask = 0x8008001;
        break;
    }
    if (unknown == 1) {
        mask |= 0x400000;
    }
    return mask;
}

// Contact and power against the pitcher at hand, as parts of the highest rating. A batter that the flag
// is set for has two more ranges for each.
int BatterStrengthsToMask(float a, float b, int unknown)
{
    int mask = ContactToMask(a);
    mask |= PowerToMask(b);
    if (unknown) {
        mask |= ContactAgainstPitcherToMask(a);
        mask |= PowerAgainstPitcherToMask(b);
    }
    return mask;
}

// 1 when the first number is the smaller one, 2 when it is the larger one.
int CompareToMask(int a, int b)
{
    if (a < b) {
        return 1;
    }
    return a > b ? 2 : 0;
}

// One bit for each fielding position, in an order of its own.
int PositionToBit(int position)
{
    switch (position) {
    case POSITION_PITCHER:
        return 0x40;
    case POSITION_CATCHER:
        return 0x10;
    case POSITION_FIRST_BASE:
        return 1;
    case POSITION_SECOND_BASE:
        return 2;
    case POSITION_THIRD_BASE:
        return 4;
    case POSITION_SHORTSTOP:
        return 0x200;
    case POSITION_LEFT_FIELD:
        return 0x20;
    case POSITION_CENTER_FIELD:
        return 8;
    case POSITION_RIGHT_FIELD:
        return 0x80;
    case POSITION_DESIGNATED_HITTER:
        return 0x400;
    }
    return 0;
}

// The recordings of a side's names. There is only one set.
int TeamSideToMask(int side)
{
    return 1;
}

// The recording for yes or the one for no.
int BoolToMask(int value)
{
    return value == 0 ? 2 : 1;
}

// Whether a line may use this value for a parameter: it has not been said since the values were last
// cleared, and it does not repeat what the line before it said in other words.
int IsNewParameterValue(EventSpec*, int parameter, unsigned int value, unsigned int)
{
    int isNew = 0;
    if (parameter <= 18) {
        int last = cParameterHistory::sLastValues[parameter - 1];
        if (parameter == 13) {
            isNew = cParameterHistory::sParameter13.mSaid == 0;
        } else if (parameter == 17) {
            if (!(value & cParameterHistory::sParameter17.mSaid)) {
                isNew = 1;
            }
        } else if (parameter == 18) {
            if (!(value & cParameterHistory::sParameter18.mSaid)) {
                isNew = 1;
            }
        } else if (parameter == 6) {
            isNew = IsNewParameter6Value(value);
        } else if (parameter == 5) {
            isNew = IsNewParameter5Value(value);
        } else if (parameter == 4) {
            isNew = IsNewParameter4Value(value);
        } else if (last != value) {
            isNew = 1;
        }
    }
    return isNew;
}

// A new batter: forgets what was said about the one before him.
void ClearBatterParameterValues()
{
    cParameterHistory::sParameter17.mSaidNow = 0;
    cParameterHistory::sLinesWithParameter7 = 0;
    cParameterHistory::sLinesWithParameter8 = 0;
    cParameterHistory::sParameter18.mSaid = 0;
    cParameterHistory::sParameter18.mSaidNow = 0;
    cParameterHistory::sParameter13.mSaid = 0;
    cParameterHistory::sParameter13.mSaidNow = 0;
    cParameterHistory::sParameter17.mSaid = 0;
    cParameterHistory::sLastValues[4] = 0;
    cParameterHistory::sLastValues[5] = 0;
    cParameterHistory::sLastValues[7] = 0;
    cParameterHistory::sLastValues[3] = 0;
    cParameterHistory::sLastValues[17] = 0;
}

// Forgets the first two parameters.
void ClearFirstParameterValues()
{
    cParameterHistory::sLastValues[0] = -1;
    cParameterHistory::sLastValues[1] = -1;
}

// What was said while the line was put together counts from the next line on.
void CommitSaidValues()
{
    cParameterHistory::sParameter18.mSaid = cParameterHistory::sParameter18.mSaidNow;
    cParameterHistory::sParameter18.mSaidNow = 0;
    cParameterHistory::sParameter13.mSaid = cParameterHistory::sParameter13.mSaidNow;
    cParameterHistory::sParameter13.mSaidNow = 0;
    cParameterHistory::sParameter17.mSaid = cParameterHistory::sParameter17.mSaidNow;
    cParameterHistory::sParameter17.mSaidNow = 0;
}

// Forgets everything that was said.
void ResetParameterValues()
{
    for (int i = 0; i < 18; i++) {
        cParameterHistory::sLastValues[i] = -1;
    }
    cParameterHistory::sLinesWithParameter7 = 0;
    cParameterHistory::sLinesWithParameter8 = 0;
    cParameterHistory::sLastEvent = 1848;
}

// Whether a value for parameter 5 says something that the last value of parameter 4 did not say.
// The two do not name their cases alike, so the bits are compared pair by pair.
int IsNewParameter5Value(int value)
{
    int last = cParameterHistory::sLastValues[3];
    int isNew = 1;
    if (((value & 1) && (last & 4)) || ((value & 4) && (last & 0x20)) || ((value & 8) && (last & 4)) ||
        ((value & 2) && (last & 8))) {
        isNew = 0;
    }
    return isNew;
}

// The same for parameter 4, against the last values of parameters 5 and 6.
int IsNewParameter4Value(int value)
{
    int last = cParameterHistory::sLastValues[4];
    int last5 = cParameterHistory::sLastValues[5];
    int isNew = 1;
    if (((last & 1) && (value & 4)) || ((last & 4) && (value & 0x20)) || ((last & 8) && (value & 4)) ||
        ((last & 2) && (value & 8))) {
        isNew = 0;
    }
    if ((last5 & 0x20000D) && (value & 0x80)) {
        isNew = 0;
    }
    if ((last5 & 0x404840) && (value & 0x100)) {
        isNew = 0;
    }
    if ((last5 & 0x1120200) && (value & 0x40)) {
        isNew = 0;
    }
    return isNew;
}

// The same for parameter 6, against the last value of parameter 4.
int IsNewParameter6Value(int value)
{
    int last = cParameterHistory::sLastValues[3];
    int isNew = 1;
    if ((value & 0x20000D) && (last & 0x80)) {
        isNew = 0;
    }
    if ((value & 0x404840) && (last & 0x100)) {
        isNew = 0;
    }
    if ((value & 0x1120200) && (last & 0x40)) {
        isNew = 0;
    }
    return isNew;
}

// Remembers a value that a line has used.
void SaveParameterValue(EventSpec*, int parameter, unsigned int value, unsigned int)
{
    if (parameter <= 18) {
        if (parameter == 17) {
            cParameterHistory::sParameter17.mSaidNow |= 1;
        } else if (parameter == 13) {
            cParameterHistory::sParameter13.mSaidNow |= 1;
        } else if (parameter == 18) {
            cParameterHistory::sParameter18.mSaidNow |= value;
        } else if (parameter != 7 && parameter != 8) {
            cParameterHistory::sLastValues[parameter - 1] = value;
        }
    }
}

// Called for each line that may be said. Parameter 7 is remembered for one line and parameter 8 for
// two.
int ExpireParameterValues(EventSpec*)
{
    if (cParameterHistory::sLinesWithParameter7 == 1) {
        cParameterHistory::sLastValues[6] = -1;
        cParameterHistory::sLinesWithParameter7 = 0;
    } else if (cParameterHistory::sLastValues[6] != -1) {
        cParameterHistory::sLinesWithParameter7 = 1;
    }
    if (cParameterHistory::sLinesWithParameter8 == 2) {
        cParameterHistory::sLastValues[7] = -1;
        cParameterHistory::sLinesWithParameter8 = 0;
    } else if (cParameterHistory::sLastValues[7] != -1) {
        cParameterHistory::sLinesWithParameter8++;
    }
    return 1;
}

// The speech library wants part of a sample bank played. When the event is a new one, the choice of lines
// is told that it was spoken.
int RequestSample(SPCHType_SampleRequestData* request)
{
    int event = request->event.event;
    if (event != cParameterHistory::sLastEvent) {
        Commentary::Get()->GetSpeechDB()->OnEventSaid(event);
        cParameterHistory::sLastEvent = event;
    }
    return Commentary::Get()->PlaySample(request->handle, request->offset, request->size, request->interrupt);
}

// Whether the batter has hit more than one single in this game.
int SeveralSinglesToMask(unsigned int value)
{
    return value > 1 ? 1 : 2;
}

// Whether the batter has hit more than one double in this game.
int SeveralDoublesToMask(unsigned int value)
{
    return value > 1 ? 1 : 2;
}

// Whether the fielding team has made more than one error.
int SeveralErrorsToMask(int value)
{
    return value <= 1 ? 2 : 1;
}

// Home plate and the three bases.
int BaseToBit(int base)
{
    switch (base) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 8;
    }
    return 0;
}

// How much of the game is over: a third, two thirds, or more.
int GameProgressToMask(unsigned int inningLimit, unsigned int inning)
{
    int mask = 0;
    if (inningLimit != 0) {
        float progress = (float)inning / (float)inningLimit;
        if (progress <= 0.34f) {
            mask = 1;
        } else if (progress <= 0.67f) {
            mask = 2;
        } else {
            mask = 4;
        }
    }
    return mask;
}

// Which part of the inning it is, for the line that sums up the inning.
int InningStateToMask(const PlayState* play)
{
    return InningStateToMask(play->mPitcher->mScene->mBackend->mSettings->mInningLimit, play->mInning,
                             play->mHalf, play->mOuts);
}

// The end of a half-inning, the bottom half, and the last inning and extra innings.
int InningStateToMask(int inningLimit, unsigned int inning, int half, int outs)
{
    int mask;
    if (outs == 3) {
        if (half == 0) {
            mask = 0x80;
        } else {
            mask = 0x100;
        }
    } else if (half == 0) {
        mask = 8;
        if (inning == inningLimit) {
            mask = 0x20;
        }
    } else {
        mask = 0x10;
    }
    if (inning > inningLimit) {
        mask |= 4;
    } else if (inning == inningLimit) {
        mask |= 0x40;
    }
    return mask;
}

// A throw that gets away. When the catcher threw it too high, the base beside the fielder who missed it counts,
// otherwise how it missed.
int ThrowMissToMask(int isOverhead, int event, int runners, cPlayer* thrower, cPlayer* receiver)
{
    int mask = 0;
    float distance;
    int base = receiver->GetNearestBase(&distance);
    if (distance > 57600.0f) {
        base = -1;
    }
    if (thrower != 0 && thrower->mSlot == 1 && isOverhead) {
        switch (base) {
        case -1:
            break;
        case 0:
            mask = 8;
            break;
        case 1:
            mask = 2;
            break;
        case 2:
            mask = 4;
            break;
        case 3:
            break;
        }
    } else if (runners > 2) {
        if (event == 11) {
            mask = 1;
        } else if (event == 5) {
            mask = 0x10;
        } else {
            mask = 0x20;
        }
    }
    return mask;
}

// No hits has the bit above ten, and 11 to 19 follow it.
int HitCountToMask(unsigned int hits)
{
    int mask = 0;
    if (hits == 0) {
        mask = 0x400;
    } else if (hits <= 10) {
        mask = 1 << (hits - 1);
    } else if (hits <= 19) {
        mask = 1 << hits;
    }
    return mask;
}

// How many hits there were, up to ten. No hit has a bit of its own.
int InningHitsToMask(unsigned int count)
{
    int mask = 1;
    if (count > 10) {
        mask = 0;
    } else if (count == 0) {
        mask = 0x400;
    } else {
        mask = 1 << (count - 1);
    }
    return mask;
}

// Innings 1 to 31.
int InningToBit(int inning)
{
    int mask = 1;
    if (inning < 1 || inning > 31) {
        mask = 0;
    } else {
        mask = 1 << (inning - 1);
    }
    return mask;
}

// Two or three outs on one play, and how they came about.
int MultiplePlayToMask(int outs, int runnersGoing, int unknown2, int unknown3, int unknown4, int hitKind)
{
    int mask = 0;
    if (outs == 2) {
        mask = 2;
    } else if (outs == 3) {
        mask = 4;
    }
    if (runnersGoing == 1) {
        mask |= 1;
    }
    if (unknown3 == 1) {
        mask |= 0x20;
    }
    if (unknown2 == 1) {
        mask |= 0x40;
    }
    if (unknown4 == 1) {
        mask |= 8;
    }
    if (hitKind == HIT_BLOOP) {
        mask |= 0x10;
    }
    return mask;
}

// Where a hit ball is going: its side of the field and how far, and whether it is on the ground, on a
// line or in the air. A ball between two fielders close to the infield has no direction.
int HitDirectionToMask(int depth, int area, int side, int unknown1, int unknown2, const cTPScene* scene)
{
    int mask = 0;
    float azimuth;
    float elevation;
    float speed;
    scene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    azimuth *= 57.295773f;
    if (((azimuth >= 25.0f && azimuth <= 38.0f) || (azimuth >= 52.0f && azimuth <= 63.0f)) && depth == 0) {
        mask = 0;
    } else if (area == 4 || area == 6) {
        switch (depth) {
        case 0:
            break;
        case 1:
            mask |= 0x800000;
            break;
        case 2:
            mask |= 0x8000;
            break;
        case 3:
            mask |= 0x100;
            if (unknown1 == 1) {
                mask |= 0x2000000;
            }
            if (unknown2 == 1) {
                mask |= 0x4000000;
            }
            break;
        }
    } else {
        switch (side) {
        case 0:
            switch (depth) {
            case 0:
                mask |= 0x80000;
                break;
            case 1:
                mask |= 0x1800000;
                break;
            case 2:
                mask |= 0x28000;
                break;
            case 3:
                mask |= 0x20300;
                if (unknown1 == 1) {
                    mask |= 0x2100000;
                }
                if (unknown2 == 1) {
                    mask |= 0x4000000;
                }
                break;
            }
            break;
        case 1:
            switch (depth) {
            case 0:
                mask |= 0x80;
                break;
            case 1:
                mask |= 0xA00080;
                break;
            case 2:
                mask |= 0x8001;
                break;
            case 3:
                mask |= 0x109;
                if (unknown1 == 1) {
                    mask |= 0x2000004;
                }
                if (unknown2 == 1) {
                    mask |= 0x4000000;
                }
                break;
            }
            break;
        case 2:
            switch (depth) {
            case 0:
                mask |= 0x2000;
                break;
            case 1:
                mask |= 0xC00000;
                break;
            case 2:
                mask |= 0x8800;
                break;
            case 3:
                mask |= 0x940;
                if (unknown1 == 1) {
                    mask |= 0x2004000;
                }
                if (unknown2 == 1) {
                    mask |= 0x4000000;
                }
                break;
            }
            break;
        }
        if (area == 2) {
            mask = 0x40020;
            if (depth == 3) {
                mask = 0x40030;
            }
        }
        if (area == 8) {
            mask = 0x1020;
            if (depth == 3) {
                mask = 0x1030;
            }
        }
    }
    return mask;
}

// A ball that no fielder can reach. The number is the one the batter's AI has for the hit.
int UnreachableHitToMask(int canReach, int hit)
{
    if (canReach || hit == -1) {
        return 0;
    }
    if (hit == 0) {
        return 1;
    }
    if (hit == 1 || hit == 2) {
        return 2;
    }
    return 4;
}

// Which gap between two infielders the hit goes through. The first angles are where the infielders
// stood as the ball was pitched.
int InfieldGapToMask(int depth, int catchDepth, int area, int hitType, int hitKind, const cTPScene* scene,
                     const COORD3* point1, const COORD3* point2, const COORD3* point3)
{
    cBallActor* ball = scene->mBall;
    float angle;
    float elevation;
    float speed;
    int mask = 0;
    ball->GetLaunchParameters(angle, elevation, speed);
    angle *= 57.295773f;
    if (hitType == 0 || hitKind == HIT_WEAK_LINE_DRIVE || (hitKind == HIT_LINE_DRIVE && depth <= 1)) {
        float first = gFirstBasemanAngle;
        float right;
        float left;
        float third = gThirdBasemanAngle;
        if (gShortstopAngle < gSecondBasemanAngle) {
            right = gShortstopAngle;
            left = gSecondBasemanAngle;
        } else {
            right = gSecondBasemanAngle;
            left = gShortstopAngle;
        }
        if (angle < right) {
            float gap = (right - first) * 0.25f;
            if (angle - first > gap && right - angle > gap) {
                mask |= 0xC;
            }
        } else if (angle < left) {
            float gap = (left - right) * 0.25f;
            if (angle - right > gap && left - angle > gap) {
                mask |= 0x14;
            }
        } else {
            float gap = (third - left) * 0.25f;
            if (angle - left > gap && third - angle > gap) {
                mask |= 0x24;
            }
        }
    } else if ((hitType == 2 && catchDepth > 1) || (hitType == 1 && depth > 0)) {
        int side = 0;
        float angle1 = atan2f(point1->x, point1->z) * 57.295773f;
        float angle2 = atan2f(point2->x, point2->z) * 57.295773f;
        float angle3 = atan2f(point3->x, point3->z) * 57.295773f;
        if (angle1 >= angle && angle >= angle2) {
            float gap = (angle1 - angle2) * 0.25f;
            if (angle - angle2 > gap && angle1 - angle > gap) {
                side = 0x80;
            }
        } else if (angle2 >= angle && angle >= angle3) {
            float gap = (angle2 - angle3) * 0.25f;
            if (angle - angle3 > gap && angle2 - angle > gap) {
                side = 0x40;
            }
        }
        COORD3 point;
        float time;
        cPlayer* fielder = scene->mUnk700->mFielderAI->FindBallFielder(&point, &time);
        float ballTime = ball->GetFirstGroundTime();
        if (side && fielder) {
            float runTime = fielder->GetRunTime(point, 3, 9);
            if (runTime > ballTime - ball->mFlightTime) {
                mask |= 2 | side;
                if (depth == 3) {
                    mask |= 1;
                    if (mask & 0x80) {
                        mask |= 0x200;
                    } else if (mask & 0x40) {
                        mask |= 0x100;
                    }
                }
            }
        }
    }
    return mask;
}

// Up to 30 runs. No run has the bit of one.
int RunsToMask(unsigned int runs)
{
    int mask = 2;
    if (runs == 0) {
        mask = 1;
    } else if (runs <= 30) {
        mask = 2 << (runs - 1);
    } else {
        mask = 0;
    }
    return mask;
}

// The runs of the team that is behind, up to 30, as in RunsToMask.
int TrailingRunsToMask(unsigned int count)
{
    int mask = 2;
    if (count == 0) {
        mask = 1;
    } else if (count <= 30) {
        mask = 2 << (count - 1);
    } else {
        mask = 0;
    }
    return mask;
}

// How many batters the pitcher has walked. More than ten have a bit in common.
int WalksToMask(unsigned int walks)
{
    int mask = 0;
    if (walks > 10) {
        mask = 0x400;
    } else if (walks != 0) {
        mask = 1 << (walks - 1);
    }
    return mask;
}

// Whether the pitcher has allowed more than one run.
int SeveralRunsAllowedToMask(unsigned int value)
{
    return value > 1 ? 1 : 2;
}

// Up to 20 runs that the pitcher has given up. More than six have a bit in common.
int RunsAllowedToMask(unsigned int runs)
{
    int mask = 0;
    if (runs >= 1 && runs <= 20) {
        mask = 1 << (runs - 1);
        if (runs > 6) {
            mask |= 0x100000;
        }
    }
    return mask;
}

// What kind of double play it is.
int DoublePlayToBit(int kind)
{
    switch (kind) {
    case DOUBLE_PLAY_3_6_1:
        return 1;
    case DOUBLE_PLAY_3_6_3:
        return 2;
    case DOUBLE_PLAY_4_6_3:
        return 4;
    case DOUBLE_PLAY_5_4_3:
        return 8;
    case DOUBLE_PLAY_6_3:
        return 0x10;
    case DOUBLE_PLAY_6_4_3:
        return 0x20;
    case DOUBLE_PLAY_UNK6:
        return 0x40;
    case DOUBLE_PLAY_STRIKEOUT:
        return 0x80;
    case DOUBLE_PLAY_ENDS_INNING:
        return 0x100;
    }
    return 0;
}

// Up to 20 singles in a season.
int SinglesToMask(int singles)
{
    int mask = 0;
    if (singles >= 1 && singles <= 20) {
        mask = 1 << singles;
    }
    return mask;
}

// Whether there was more than one hit, for the line about the singles of an inning.
int SeveralHitsToMask(unsigned int value)
{
    return value > 1 ? 1 : 2;
}

// A player's rating in three steps.
int PlayerRatingToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0f) {
        if (rating <= 0.4f) {
            mask = 4;
        } else if (rating < 0.75f) {
            mask = 2;
        } else if (rating >= 0.75f) {
            mask = 1;
        }
    }
    return mask;
}

// Whether the runner who is out was nearly safe.
int CloseCallToMask(int value)
{
    return value != 1 ? 2 : 1;
}

// How fast the pitch was, in miles an hour. Those from 95 on have a bit for each.
int PitchSpeedToMask(int, int speed)
{
    int mask;
    if (speed > 89) {
        mask = 1;
    } else if (speed > 84) {
        mask = 2;
    } else {
        mask = 4;
    }
    if (speed > 99) {
        mask |= 8;
    } else if (speed == 99) {
        mask |= 0x100;
    } else if (speed == 98) {
        mask |= 0x80;
    } else if (speed == 97) {
        mask |= 0x40;
    } else if (speed == 96) {
        mask |= 0x20;
    } else if (speed == 95) {
        mask |= 0x10;
    }
    return mask;
}

// What a player comes into the game as: a runner, the designated hitter, the batter, a fielder or a
// pitcher. A closer counts as one late in a game that the team leads by up to three runs.
int EntryPositionToMask(cPlayer* player, unsigned int inningLimit, unsigned int inning)
{
    cTPScene* scene = player->mScene;
    int side = player->mInt708;
    cBackend* game = scene->mBackend;
    int position = player->mInt460;
    int playerID = player->mInt704;
    int slot = player->mSlot;
    int battingSide = game->mGame.mState->GetBattingSide();
    cPlayer* batter = scene->GetCurrentBatter();
    int mask = 0;
    if (side == battingSide) {
        if (slot >= 10 && slot <= 12) {
            mask = 0x800;
        } else if (batter->mInt460 == POSITION_DESIGNATED_HITTER) {
            mask = 0x200;
        } else if (batter == player) {
            mask = 0x1000;
        }
    } else if (position) {
        mask = PositionToMask(position);
    } else {
        mask = 0x400;
        const cInGameTeam* team = game->mGame.mState->GetTeam(scene->mBackend->mGame.mState->mState.GetFieldingSide());
        int isCloser = 0;
        int i = 0;
        int count = team->mStaff.mClosers.GetCount();
        for (i = 0; i < count; i++) {
            if (playerID == team->mPlayers.mEntries[team->mStaff.mClosers[(unsigned char)i]].mPlayerID) {
                isCloser = 1;
                break;
            }
        }
        if (isCloser == 1) {
            float part = (float)inning / (float)inningLimit;
            int runs = scene->mBackend->mGame.mState
                           ->GetTeam(scene->mBackend->mGame.mState->mState.GetFieldingSide())->GetRuns();
            int otherRuns = scene->mBackend->mGame.mState->GetTeam(battingSide)->GetRuns();
            if (part > 0.67f && runs > otherRuns && runs - otherRuns <= 3) {
                mask = 0x2000;
            }
        }
    }
    return mask;
}

// The hand of the batter at the plate or of the pitcher. Nobody else has a line about it.
int PlayerHandToMask(cPlayer* player)
{
    cTPScene* scene = player->mScene;
    int side = player->mInt708;
    cPlayer* batter = scene->GetCurrentBatter();
    int battingSide = scene->mBackend->mGame.mState->GetBattingSide();
    int mask = 0;
    if (side == battingSide) {
        if (batter == player) {
            mask = HandToMask(player->IsLeftHandedBatter());
        }
    } else if (player->mInt460 == POSITION_PITCHER) {
        mask = HandToMask(player->IsLeftHandedPitcher());
    }
    return mask;
}

// How many earned runs a pitcher gives up in an inning, in three steps.
int PitcherRunAverageToMask(cPlayer* player)
{
    int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        float earnedRuns = player->GetPitchingStat(PITCHING_EARNED_RUNS, STATS_THIS_GAME);
        int fullInnings = player->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME);
        int outs = player->GetPitchingStat(PITCHING_OUTS, STATS_THIS_GAME);
        float innings = fullInnings + outs * 0.333333f;
        if (innings >= 0.1f) {
            float average = earnedRuns / innings;
            if (average < 0.45f) {
                return 1;
            }
            if (average < 0.85f) {
                return 2;
            }
            return 4;
        }
    }
    return 0;
}

// The batter's place in the order.
int LineupSpotToBit(int spot)
{
    switch (spot) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 8;
    case 4:
        return 0x10;
    case 5:
        return 0x20;
    case 6:
        return 0x40;
    case 7:
        return 0x80;
    case 8:
        return 0x100;
    }
    return 0;
}

// The place in the order that a double switch moves the pitcher to.
int DoubleSwitchSpotToBit(int spot)
{
    switch (spot) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 8;
    case 4:
        return 0x10;
    case 5:
        return 0x20;
    case 6:
        return 0x40;
    case 7:
        return 0x80;
    case 8:
        return 0x100;
    }
    return 0;
}

// A runner's speed in three steps.
int SpeedToMask(float speed)
{
    int mask = 0;
    if (speed >= 0.75f) {
        mask = 1;
    } else if (speed >= 0.4f) {
        mask = 2;
    } else if (speed > 0.0f) {
        mask = 4;
    }
    return mask;
}

// A batter's speed in three steps.
int BatterSpeedToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.83f) {
        mask = 1;
    } else if (rating < 0.4f) {
        mask = 4;
    } else if (rating > 0.0f) {
        mask = 2;
    }
    return mask;
}

// The side that a batter bats from: right, left or both.
int BatsToMask(int value)
{
    int mask = 0;
    if (value == 0) {
        mask = 2;
    } else if (value == 1) {
        mask = 1;
    } else if (value == 2) {
        mask = 4;
    }
    return mask;
}

// How well the bat met the ball, in steps. A bat that broke comes before them all.
int BatContactToMask(int isBroken, float quality)
{
    int mask = 0x10;
    if (isBroken) {
        mask = 1;
    } else if (quality >= 0.93f) {
        mask = 4;
    } else if (quality <= 0.5f) {
        mask = 2;
    }
    return mask;
}

// Remembers the directions in which the four infielders stand, in degrees.
void SaveInfielderAngles(cTPScene* scene)
{
    int side = scene->mBackend->mGame.mState->mState.GetFieldingSide();
    cPlayer* firstBaseman = scene->GetLineupPlayer(side, POSITION_FIRST_BASE);
    gFirstBasemanAngle = atan2f(firstBaseman->GetPosition().x, firstBaseman->GetPosition().z) * 57.295773f;
    cPlayer* secondBaseman = scene->GetLineupPlayer(side, POSITION_SECOND_BASE);
    gSecondBasemanAngle = atan2f(secondBaseman->GetPosition().x, secondBaseman->GetPosition().z) * 57.295773f;
    cPlayer* thirdBaseman = scene->GetLineupPlayer(side, POSITION_THIRD_BASE);
    gThirdBasemanAngle = atan2f(thirdBaseman->GetPosition().x, thirdBaseman->GetPosition().z) * 57.295773f;
    cPlayer* shortstop = scene->GetLineupPlayer(side, POSITION_SHORTSTOP);
    gShortstopAngle = atan2f(shortstop->GetPosition().x, shortstop->GetPosition().z) * 57.295773f;
}

// Up to eight innings are left.
int InningsLeftToMask(unsigned int inning, unsigned int inningLimit)
{
    int mask = 0;
    if (inningLimit > inning) {
        int left = inningLimit - inning;
        if (left <= 8) {
            mask = 1;
            mask <<= left - 1;
        }
    }
    return mask;
}

// Whether the player's name is recorded.
int HasRecordedNameToMask(int recorded)
{
    return recorded == 0 ? 2 : 1;
}

// Whether there was a throw in the play.
int HasThrowToMask(int value)
{
    return value == 1 ? 1 : 2;
}

// How well a visit to the mound went.
int MoundVisitToMask(int effect)
{
    int mask = 0;
    switch (effect) {
    case 0:
        mask = 4;
        break;
    case 1:
        mask = 1;
        break;
    case 2:
        mask = 2;
        break;
    }
    return mask;
}

// The pitchers who are warming up: how many, and whether they throw with the same hand.
int WarmupPitchersToMask(int count, cPlayer* first, cPlayer* second)
{
    int mask = 0;
    switch (count) {
    case 1:
        mask = 1;
        if (first != 0 && first->IsLeftHandedPitcher()) {
            mask |= 4;
        } else {
            mask |= 0x10;
        }
        break;
    case 2:
        mask = 2;
        if (first != 0 && second != 0 && first->IsLeftHandedPitcher() && second->IsLeftHandedPitcher()) {
            mask |= 8;
        } else if (first != 0 && second != 0 && !first->IsLeftHandedPitcher() && !second->IsLeftHandedPitcher()) {
            mask |= 0x20;
        } else {
            mask |= 0x40;
        }
        break;
    }
    return mask;
}

// The hit that the batter still needs for the cycle.
int CycleToMask(int needsDouble, int needsTriple, int needsHomeRun, int needsSingle)
{
    int mask = 0;
    if (needsDouble) {
        mask = 2;
    } else if (needsTriple) {
        mask = 4;
    } else if (needsHomeRun) {
        mask = 8;
    } else if (needsSingle) {
        mask = 1;
    }
    return mask;
}

// How tired a pitcher is. An arm that has not warmed up has no line.
int FatigueToMask(float stamina, float warmth)
{
    int mask = 0;
    if (warmth > 0.75f) {
        if (stamina >= 0.7f) {
            mask = 1;
        } else if (stamina >= 0.4f) {
            mask = 2;
        } else {
            mask = 4;
        }
    }
    return mask;
}

// Which batting record the batter is closing in on.
int BattingMilestoneToMask(int record)
{
    switch (record) {
    case 0:
        return 1;
    case 1:
        return 0x10;
    case 2:
        return 2;
    case 3:
        return 0x20;
    case 4:
        return 0x40;
    case 5:
        return 0x2000;
    case 6:
        return 0x8000;
    case 7:
        return 1;
    case 8:
        return 0x10;
    case 9:
        return 2;
    case 10:
        return 0x20;
    case 11:
        return 0x40;
    case 12:
        return 4;
    case 13:
        return 8;
    case 14:
        return 0x80;
    case 15:
        return 0x100;
    }
    return 0;
}

// Which pitching record the pitcher is closing in on.
int PitchingMilestoneToMask(int record)
{
    switch (record) {
    case 0:
        return 4;
    case 1:
        return 0x100;
    case 2:
        return 0x20;
    case 3:
        return 0x1000;
    case 4:
        return 8;
    case 5:
        return 4;
    case 6:
        return 0x100;
    case 7:
        return 0x20;
    case 8:
        return 0x1000;
    case 9:
        return 0x200;
    case 10:
        return 0x400;
    case 11:
        return 0x800;
    case 12:
        return 8;
    }
    return 0;
}

// The record is broken, tied, or one away.
int MilestoneMarginToMask(int margin)
{
    switch (margin) {
    case 1:
        return 1;
    case 0:
        return 2;
    case -1:
        return 4;
    }
    return 0;
}

// A milestone with the flag set has another mask than one without.
int MilestoneFlagToMask(int value)
{
    return value == 0 ? 8 : 1;
}

// A batting record is one for a career or one for a season.
int BattingMilestoneSpanToMask(int record, int remaining)
{
    switch (record) {
    case RECORD_CAREER_HITS:
        return 8;
    case RECORD_CAREER_RUNS:
        return 8;
    case RECORD_CAREER_STEALS:
        return 8;
    case RECORD_CAREER_HOME_RUNS:
        return 8;
    case RECORD_CAREER_RUNS_BATTED_IN:
        return 8;
    case RECORD_CAREER_HITS_MILESTONE:
        return 8;
    case RECORD_CAREER_HOME_RUNS_MILESTONE:
        return 8;
    case RECORD_SEASON_HITS:
        return 2;
    case RECORD_SEASON_RUNS:
        return 2;
    case RECORD_SEASON_STEALS:
        return 2;
    case RECORD_SEASON_HOME_RUNS:
        return 2;
    case RECORD_SEASON_RUNS_BATTED_IN:
        return 2;
    case RECORD_SEASON_DOUBLES:
        return 2;
    case RECORD_SEASON_TRIPLES:
        return 2;
    case RECORD_SEASON_WALKS:
        return 2;
    case RECORD_SEASON_STRIKEOUTS:
        return 2;
    }
    return 0;
}

// The same for a pitching record.
int PitchingMilestoneSpanToMask(int record)
{
    switch (record) {
    case 0:
        return 8;
    case 1:
        return 8;
    case 2:
        return 8;
    case 3:
        return 8;
    case 4:
        return 8;
    case 5:
        return 2;
    case 6:
        return 2;
    case 7:
        return 2;
    case 8:
        return 2;
    case 9:
        return 2;
    case 10:
        return 2;
    case 11:
        return 2;
    case 12:
        return 2;
    }
    return 0;
}

// Three ballparks have no line about the sky, and two have one of their own by day or by night.
int CloudCoverToMask(int ballpark, int timeOfDay)
{
    if (ballpark == 39 || ballpark == 10 || ballpark == 25) {
        return 0;
    }
    if ((ballpark == 22 && timeOfDay == 2) || (ballpark == 21 && timeOfDay == 0)) {
        return 2;
    }
    return 1;
}

// Up to ten runs walked in. The bit above them stands for more.
int WalkedInRunsToMask(int runs)
{
    if (runs <= 10) {
        return 1 << runs;
    }
    return 0x800;
}

// Turns a number of innings into the number of its recording: they begin at 50.
void InningsToRecording(int* value)
{
    *value -= 50;
}

// The same for recordings that begin at 9.
void NumberFromNineToRecording(int* value)
{
    *value -= 9;
}

// Turns a pitcher's strikeouts of a season into the number of their recording: they begin at 199.
void StrikeoutsToRecording(int* value)
{
    *value -= 199;
}

// The pitcher, the catcher and the other fielders.
int PositionGroupToMask(int position)
{
    int mask = 0;
    switch (position) {
    case POSITION_PITCHER:
        mask = 0x21;
        break;
    case POSITION_CATCHER:
        mask = 0x28;
        break;
    case POSITION_FIRST_BASE:
    case POSITION_SECOND_BASE:
    case POSITION_THIRD_BASE:
    case POSITION_SHORTSTOP:
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
        mask = 0x60;
        break;
    case -1:
    case POSITION_DESIGNATED_HITTER:
    case POSITION_RELIEVER:
        break;
    }
    return mask;
}

// A batter's power, if it is among the lowest or the highest.
int PowerToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.2) {
        mask |= 0x40;
    }
    if (rating >= 0.75 && rating < 1.01) {
        mask |= 0x20;
    }
    return mask;
}

// A batter's contact in steps, with a second bit for the lowest and the highest.
int ContactToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.2) {
        mask |= 0x100;
    }
    if (rating >= 0.0 && rating < 0.2) {
        mask |= 1;
    }
    if (rating >= 0.2 && rating < 0.4) {
        mask |= 8;
    }
    if (rating >= 0.4 && rating < 0.75) {
        mask |= 2;
    }
    if (rating >= 0.75 && rating < 1.01) {
        mask |= 4;
    }
    if (rating >= 0.75 && rating < 1.01) {
        mask |= 0x80;
    }
    return mask;
}

// A batter's power, when the one who pitches is a pitcher.
int PowerAgainstPitcherToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.5 && rating < 1.01) {
        mask |= 0x800;
    }
    return mask;
}

// A batter's contact, when the one who pitches is a pitcher.
int ContactAgainstPitcherToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.4) {
        mask |= 0x1000;
    }
    if (rating >= 0.4 && rating < 0.6) {
        mask |= 0x2000;
    }
    if (rating >= 0.6 && rating < 1.01) {
        mask |= 0x400;
    }
    return mask;
}

// How good a batter is against left-handed pitchers, in four steps.
int AgainstLeftToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.6) {
        mask |= 8;
    }
    if (rating >= 0.6 && rating < 0.8) {
        mask |= 4;
    }
    if (rating >= 0.8 && rating < 0.9) {
        mask |= 2;
    }
    if (rating >= 0.9 && rating < 1.01) {
        mask |= 1;
    }
    return mask;
}

// How good a batter is against right-handed pitchers, in the same four steps.
int AgainstRightToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.6) {
        mask |= 8;
    }
    if (rating >= 0.6 && rating < 0.8) {
        mask |= 4;
    }
    if (rating >= 0.8 && rating < 0.9) {
        mask |= 2;
    }
    if (rating >= 0.9 && rating < 1.01) {
        mask |= 1;
    }
    return mask;
}

// How good a contact hitter a batter is, in four steps.
int ContactHitterToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.6) {
        mask |= 8;
    }
    if (rating >= 0.6 && rating < 0.7) {
        mask |= 4;
    }
    if (rating >= 0.7 && rating < 0.85) {
        mask |= 2;
    }
    if (rating >= 0.85 && rating < 1.01) {
        mask |= 1;
    }
    return mask;
}

// How well a batter bunts, in four steps.
int BuntingToMask(float rating)
{
    int mask = 0;
    if (rating >= 0.0 && rating < 0.5) {
        mask |= 8;
    }
    if (rating >= 0.5 && rating < 0.7) {
        mask |= 4;
    }
    if (rating >= 0.7 && rating < 0.8) {
        mask |= 2;
    }
    if (rating >= 0.8 && rating < 1.01) {
        mask |= 1;
    }
    return mask;
}

// A starter's stamina in three steps.
int StarterStaminaToMask(float stamina)
{
    int mask = 0;
    if (stamina >= 0.0 && stamina < 0.65) {
        mask |= 4;
    }
    if (stamina >= 0.65 && stamina < 0.85) {
        mask |= 2;
    }
    if (stamina >= 0.85 && stamina < 1.01) {
        mask |= 1;
    }
    return mask;
}

// A reliever's stamina in three steps.
int RelieverStaminaToMask(float stamina)
{
    int mask = 0;
    if (stamina >= 0.0 && stamina < 0.3) {
        mask |= 0x20;
    }
    if (stamina >= 0.3 && stamina < 0.5) {
        mask |= 0x10;
    }
    if (stamina >= 0.5 && stamina < 1.01) {
        mask |= 8;
    }
    return mask;
}

// The batting average that the pitcher allows.
int OpponentAverageToMask(float average)
{
    int mask = 0;
    if (average >= 0.0 && average < 0.05) {
        mask |= 1;
    }
    if (average >= 0.05 && average < 0.1) {
        mask |= 2;
    }
    if (average >= 0.1 && average < 0.2) {
        mask |= 4;
    }
    if (average >= 0.2 && average < 0.3) {
        mask |= 8;
    }
    if (average >= 0.3 && average < 0.4) {
        mask |= 0x10;
    }
    if (average >= 0.4 && average < 0.5) {
        mask |= 0x20;
    }
    return mask;
}

// How many batters the pitcher walks in nine innings.
int WalksPerNineToMask(int walks)
{
    int mask = 0;
    if (walks >= 0 && walks <= 1) {
        mask |= 0x200;
    }
    if (walks > 2) {
        mask |= 0x400;
    }
    return mask;
}

// How many batters the pitcher strikes out in nine innings.
int StrikeoutsPerNineToMask(int strikeouts)
{
    int mask = 0;
    if (strikeouts >= 0 && strikeouts <= 5) {
        mask |= 0x40;
    }
    if (strikeouts > 6) {
        mask |= 1;
    }
    return mask;
}

// How many runs one team leads by. The recordings have ranges of their own that overlap.
int LeadToMask(int lead)
{
    int mask = 0;
    if (lead >= 0 && lead <= 3) {
        mask |= 1;
    }
    if (lead >= 4 && lead <= 6) {
        mask |= 2;
    }
    if (lead > 6) {
        mask |= 4;
    }
    if (lead == 0) {
        mask |= 8;
    }
    if (lead >= 1 && lead <= 3) {
        mask |= 0x10;
    }
    if (lead >= 1 && lead <= 6) {
        mask |= 0x20;
    }
    if (lead >= 1 && lead <= 10) {
        mask |= 0x40;
    }
    if (lead > 10) {
        mask |= 0x80;
    }
    if (lead == 1) {
        mask |= 0x100;
    }
    if (lead > 5) {
        mask |= 0x200;
    }
    return mask;
}

// The same for the lines that go with the state of the game.
int GameLeadToMask(int lead)
{
    int mask = 0;
    if (lead == 0) {
        mask |= 8;
    }
    if (lead == 1) {
        mask |= 0x20;
    }
    if (lead >= 0 && lead <= 1) {
        mask |= 0x800;
    }
    if (lead >= 0 && lead <= 3) {
        mask |= 0x80;
    }
    if (lead >= 0 && lead <= 6) {
        mask |= 0x100;
    }
    if (lead >= 0 && lead <= 10) {
        mask |= 0x200;
    }
    if (lead > 5) {
        mask |= 0x100000;
    }
    if (lead > 10) {
        mask |= 0x400;
    }
    if (lead > 0) {
        mask |= 0x40000;
    }
    if (lead > 0) {
        mask |= 0x80000;
    }
    if (lead > 2) {
        mask |= 0x8000;
    }
    if (lead > 2) {
        mask |= 0x10000;
    }
    if (lead > 4) {
        mask |= 0x40;
    }
    if (lead > 4) {
        mask |= 0x4000;
    }
    if (lead > 9) {
        mask |= 0x1000;
    }
    if (lead >= 0 && lead <= 3) {
        mask |= 1;
    }
    if (lead >= 4 && lead <= 6) {
        mask |= 2;
    }
    if (lead > 6) {
        mask |= 4;
    }
    return mask;
}

// Both teams together have scored five runs at the most.
int TotalRunsToMask(int runs)
{
    int mask = 0;
    if (runs >= 0 && runs <= 5) {
        mask |= 0x2000;
    }
    return mask;
}

// Cold, mild and warm, in degrees Fahrenheit.
int TemperatureToMask(float temperature)
{
    int mask = 0;
    if (temperature >= 0.0 && temperature < 60.0) {
        mask |= 4;
    }
    if (temperature >= 60.0 && temperature < 80.0) {
        mask |= 2;
    }
    if (temperature >= 80.0) {
        mask |= 1;
    }
    return mask;
}

// The pattern that the grass is mowed in.
int MowPatternToMask(int pattern)
{
    int mask = 0;
    if (pattern == 1) {
        mask |= 1;
    }
    if (pattern == 0) {
        mask |= 2;
    }
    if (pattern == 2) {
        mask |= 4;
    }
    return mask;
}

// Which bases are taken, for the fielders' calls.
int BasesTakenToMask(int a, int b, int c)
{
    return kBasesTakenMasks[a ? 1 : 0][b ? 1 : 0][c ? 1 : 0];
}

// How many are out, for the fielders' calls.
int CalledOutsToMask(int value)
{
    int mask = 0;
    if (value == 0) {
        mask = 1;
    } else if (value == 1) {
        mask = 2;
    } else if (value == 2) {
        mask = 4;
    }
    return mask;
}

// How tense the game is for the crowd: a close game, a close one near its end, or whether the team at
// bat is behind.
int GameTensionToMask(const cTPScene* scene)
{
    cBackend* game = scene->mBackend;
    int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int fieldingRuns = game->mGame.mState->GetTeam(game->mGame.mState->mState.GetFieldingSide())->GetRuns();
    int battingRuns = game->mGame.mState->GetTeam(game->mGame.mState->GetBattingSide())->GetRuns();
    int mask;
    int difference = homeRuns - awayRuns;
    if ((difference < 0 ? -difference : difference) <= 3) {
        mask = 1;
        if ((float)(game->mGame.mState->mState.mInning + 1) / (float)game->mSettings->mInningLimit > 0.66f) {
            mask = 8;
        }
    } else if (fieldingRuns > battingRuns) {
        mask = 4;
    } else {
        mask = 2;
    }
    return mask;
}

// The base to throw to, for the fielders' calls.
int ThrowBaseToMask(int value)
{
    int mask = 0;
    if (value == 1) {
        mask = 1;
    } else if (value == 2) {
        mask = 2;
    } else if (value == 3) {
        mask = 4;
    }
    return mask;
}

// Which number of the batter's season a line gives.
int SeasonStatToMask(int stat)
{
    int mask = 0;
    switch (stat) {
    case 0:
        mask = 0x40;
        break;
    case 1:
        mask = 0x10;
        break;
    case 2:
        mask = 2;
        break;
    case 3:
        mask = 1;
        break;
    case 4:
        mask = 4;
        break;
    case 5:
        mask = 8;
        break;
    case 6:
        mask = 0x200;
        break;
    case 7:
        mask = 0x20;
        break;
    case 8:
        mask = 0;
        break;
    }
    return mask;
}

// Tied, the home team could win with its next run, or the team at bat is one run behind.
int ScoreSituationToMask(const PlayState* play)
{
    cBackend* game = play->mPitcher->mScene->mBackend;
    unsigned int inningLimit = game->mSettings->mInningLimit;
    int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int mask = 0;
    int high = homeRuns;
    int low = awayRuns;
    int leader = TEAM_HOME;
    if (high < low) {
        high = awayRuns;
        low = homeRuns;
        leader = TEAM_AWAY;
    }
    if (awayRuns == homeRuns) {
        mask = 1;
        if (play->mBattingSide == TEAM_HOME && play->mInning >= inningLimit) {
            mask = 4;
        }
    } else if (leader != play->mBattingSide && high - low == 1) {
        mask = 2;
    }
    return mask;
}

// Up to ten double plays.
int DoublePlaysToMask(int doublePlays)
{
    int mask = 0;
    if (doublePlays >= 1 && doublePlays <= 10) {
        mask = 1 << (doublePlays - 1);
    }
    return mask;
}

// How good a pitch of the pitcher's is.
int PitchRatingToMask(int rating)
{
    int mask = 0;
    if (rating > 90) {
        mask = 2;
    } else if (rating > 80) {
        mask = 4;
    } else if (rating > 60) {
        mask = 8;
    } else if (rating >= 0) {
        mask = 0x10;
    }
    return mask;
}

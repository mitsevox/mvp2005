// liveplayenum.cpp: chooses the play the fielders make (EA's
// /mvp2004/source/common/ai/fielder/liveplayenum.cpp, first named at 0x80207B00). Its edges are not
// in the binary.
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/collider.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/clamp.h"
#include "common/interface/fieldermarkers.h"

extern "C" void ReturnOwnedActionChain(cPlayerAction* first);
extern "C" int ReportDebugMessage(const char* format, ...);

// Uses the shared play evaluation for a half-inning with no outs.
void FieldingPredictor::EvaluateNoOutsPlay(int mode)
{
    ChooseOutOrDoublePlay(mode);
}

// Chooses the outs to go for with fewer than two out: the run that must not score, then a force the
// fielder with the ball makes alone, a double play, a force, and last the likeliest out.
void FieldingPredictor::ChooseOutOrDoublePlay(int priority)
{
    bool found = false;
    OutPair pair;
    bool doublePlay = FindDoublePlay(&pair, 1);
    int unassisted = FindUnassistedForce();
    LivePlayEstimates* estimates = &mSituation.mEstimates;
    int last = FindLastEligibleRunnerSlot();
    if (priority == PRIORITY_STOP_RUN) {
        const float sure = 0.3f;
        if (!doublePlay || pair.mMargins[1] < sure || GetOutCount() == 0) {
            RunnerForecast* runner = 0;
            if (last != -1) {
                runner = estimates->GetRunner(last);
                RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(last);
                if (chance->mBase == BASE_HOME) {
                    bool tryHome = false;
                    bool winningRun = false;
                    const float far = 1560.0f * 1560.0f;
                    if (IsWinningRun(last) == true && chance->mKind == OUT_BY_THROW)
                        winningRun = true;
                    else if (chance->mBallDistance > far) {
                        if (runner->mAdvancing == 1 || chance->mNotClose == 0)
                            tryHome = true;
                    } else if (runner->mBase == BASE_HOME && runner->mOffBase == 1 &&
                               runner->mAdvancing == 1 && runner->mProgress > 0.15f) {
                        tryHome = true;
                    }
                    if (tryHome == true || winningRun == true) {
                        const float late = -0.5f;
                        if (chance->mMargin > late || winningRun == true) {
                            found = true;
                            mSituation.mOutCandidates.SetCount(1);
                            mSituation.mOutCandidates.mEntries[0].mBase = BASE_HOME;
                            mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
                            mSituation.mOutCandidates.mEntries[0].mInTime = chance->mInTime;
                            mSituation.mOutCandidates.mEntries[0].mForced = chance->mForced;
                            mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
                            mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
                        }
                    }
                }
            }
        }
    }
    if (!found) {
        if (unassisted != -1 &&
            (!doublePlay ||
             (doublePlay == true &&
              unassisted != estimates->GetOutChance(pair.mSlots[0])->mBase))) {
            doublePlay = false;
            for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
                RunnerOutChance* chance = estimates->GetOutChance(slot);
                if (chance->mBase == unassisted) {
                    mSituation.mOutCandidates.SetCount(1);
                    mSituation.mOutCandidates.mEntries[0].mBase = chance->mBase;
                    mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
                    mSituation.mOutCandidates.mEntries[0].mInTime = 1;
                    mSituation.mOutCandidates.mEntries[0].mForced = 1;
                    mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
                    mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
                    found = true;
                    break;
                }
            }
        }
        if (doublePlay == true) {
            bool firstAndBatter =
                pair.mSlots[0] == kSlotRunnerFirst && pair.mSlots[1] == kSlotBatter;
            mSituation.mOutCandidates.SetCount(2);
            for (int i = 0; i < 2; ++i) {
                RunnerOutChance* chance = estimates->GetOutChance(pair.mSlots[i]);
                mSituation.mOutCandidates.mEntries[i].mBase = chance->mBase;
                mSituation.mOutCandidates.mEntries[i].mMargin = pair.mMargins[i];
                mSituation.mOutCandidates.mEntries[i].mInTime = 1;
                mSituation.mOutCandidates.mEntries[i].mForced = 1;
                mSituation.mOutCandidates.mEntries[i].mFirstAndBatter = firstAndBatter;
                mSituation.mOutCandidates.mEntries[i].mRunner = chance->mRunner;
                mSituation.mOutCandidates.mEntries[i].mKind = chance->mKind;
                mScene->mUnk700->mRunnerAI->CheckFirstRunnerForOut();
            }
            mSituation.mOutCandidates.mEntries[1].mKind = OUT_BY_THROW;
            found = true;
        } else if (!found) {
            RunnerOutChance* chance = 0;
            bool force = false;
            for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
                chance = estimates->GetOutChance(slot);
                if (chance->mClose == 1 && chance->mInTime == 1) {
                    force = false;
                    break;
                }
                RunnerForecast* runner = estimates->GetRunner(slot);
                if (chance->mInTime == 1 && chance->mForced == 1) {
                    force = true;
                    break;
                }
            }
            if (force == true) {
                mSituation.mOutCandidates.SetCount(1);
                mSituation.mOutCandidates.mEntries[0].mBase = chance->mBase;
                mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
                mSituation.mOutCandidates.mEntries[0].mInTime = 1;
                mSituation.mOutCandidates.mEntries[0].mForced = chance->mForced;
                mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
                mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
                found = true;
            }
        }
        if (!found)
            ChooseLikeliestOut();
    }
}

// Chooses the out that ends the half-inning. A force made with time to spare goes first, the batter
// at first base before the others, else the one nearest to the ball. Then a force with any time to
// spare, then the run that wins the game, and last the likeliest out.
void FieldingPredictor::ChooseLastOut(int priority)
{
    LivePlayEstimates* estimates = &mSituation.mEstimates;
    bool found = false;
    if (estimates->mOutInTime == 1 && estimates->mForceChance == 1) {
        float nearest = 10800.0f * 10800.0f;
        float margin = -99.0f;
        const float sure = 0.9f;
        const float close = 840.0f * 840.0f;
        int best = -1;
        RunnerOutChance* chance = estimates->GetOutChance(kSlotBatter);
        if (chance->mRunner && chance->mBase == BASE_FIRST && chance->mMargin > sure &&
            chance->mBallDistance < close) {
            nearest = chance->mBallDistance;
            best = kSlotBatter;
            margin = chance->mMargin;
        } else {
            for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
                chance = estimates->GetOutChance(slot);
                if (chance->mInTime == 1 && chance->mForced == 1 && chance->mMargin > sure &&
                    chance->mBallDistance < nearest) {
                    nearest = chance->mBallDistance;
                    best = slot;
                    margin = chance->mMargin;
                }
            }
        }
        if (best == -1) {
            margin = -99.0f;
            for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
                chance = estimates->GetOutChance(slot);
                if (chance->mInTime == 1 && chance->mForced == 1 && chance->mMargin > 0.0f &&
                    chance->mBallDistance < nearest) {
                    nearest = chance->mBallDistance;
                    best = slot;
                    margin = chance->mMargin;
                }
            }
        }
        if (best != -1) {
            chance = estimates->GetOutChance(best);
            mSituation.mOutCandidates.SetCount(1);
            mSituation.mOutCandidates.mEntries[0].mBase = chance->mBase;
            mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
            mSituation.mOutCandidates.mEntries[0].mInTime = 1;
            mSituation.mOutCandidates.mEntries[0].mForced = 1;
            mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
            mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
            found = true;
        }
    }
    if (!found) {
        int last = FindLastEligibleRunnerSlot();
        if (priority == PRIORITY_STOP_RUN && last != -1) {
            RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(last);
            if (chance->mBase == BASE_HOME && chance->mKind == OUT_BY_THROW &&
                IsWinningRun(last) == true) {
                found = true;
                mSituation.mOutCandidates.SetCount(1);
                mSituation.mOutCandidates.mEntries[0].mBase = BASE_HOME;
                mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
                mSituation.mOutCandidates.mEntries[0].mInTime = chance->mInTime;
                mSituation.mOutCandidates.mEntries[0].mForced = chance->mForced;
                mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
                mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
            }
        }
        if (!found)
            ChooseLikeliestOut();
    }
}

// Chooses an out when there is no force to make. The leading runner the ball beats in a close play
// goes first. That out is passed over when a runner ahead of them would beat the next throw to
// their own base, or be less than 0.2 seconds behind it. Else it looks at the runners from the
// leading one on and keeps the one with the largest margin. It stops at one it keeps when the margin
// is over 0.1 seconds or the out is by a run.
void FieldingPredictor::ChooseLikeliestOut()
{
    LivePlayEstimates* estimates = &mSituation.mEstimates;
    if (estimates->mRunnerCount == 0) {
        mSituation.mOutCandidates.mNoOut = 1;
        mSituation.mOutCandidates.mNotClose = 1;
    }
    if (estimates->mOutInTime == 1) {
        RunnerOutChance* chance = 0;
        cPlayer* runner = 0;
        RunnerForecast* ahead = 0;
        int aheadBase = -1;
        for (ePlayerSlot slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
            chance = estimates->GetOutChance(slot);
            if (chance->mInTime == 1 && chance->mNotClose == 0) {
                runner = chance->mRunner;
                break;
            }
            if (chance->mNotClose == 1) {
                ahead = mSituation.mEstimates.GetRunner(chance->mRunner->mSlot);
                aheadBase = chance->mBase;
            }
        }
        bool skip = false;
        if (!runner)
            skip = true;
        else if (ahead && aheadBase > chance->mBase) {
            int byRun = 0;
            int toPath = 0;
            float outTime = EstimateBallTime(chance->mBase, &byRun, &toPath);
            float nextTime = outTime + EstimateNextThrowTime(chance->mBase, aheadBase);
            float aheadTime = 0.0f;
            if (ahead->mBase == aheadBase)
                aheadTime = ahead->mTime;
            else
                aheadTime = ahead->mNextTime;
            const float spare = 0.2f;
            if (aheadTime < nextTime + spare)
                skip = true;
        }
        if (!skip) {
            mSituation.mOutCandidates.SetCount(1);
            mSituation.mOutCandidates.mEntries[0].mBase = chance->mBase;
            mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
            mSituation.mOutCandidates.mEntries[0].mInTime = 1;
            mSituation.mOutCandidates.mEntries[0].mForced = 0;
            mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
            mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
            mSituation.mOutCandidates.mEntries[0].mByRelay = chance->mByRelay;
            mSituation.mOutCandidates.mEntries[0].mChancePlay = chance->mUnk24;
            if (estimates->mUnk18 == 1)
                mSituation.mOutCandidates.mUnkBC = 1;
            return;
        }
    }
    float best = -1.0f;
    bool any = false;
    for (ePlayerSlot slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        RunnerOutChance* chance = estimates->GetOutChance(slot);
        if (chance->mRunner && (chance->mMargin > best || !any)) {
            mSituation.mOutCandidates.SetCount(1);
            mSituation.mOutCandidates.mEntries[0].mBase = chance->mBase;
            mSituation.mOutCandidates.mEntries[0].mMargin = chance->mMargin;
            mSituation.mOutCandidates.mEntries[0].mInTime = 0;
            mSituation.mOutCandidates.mEntries[0].mForced = 0;
            mSituation.mOutCandidates.mEntries[0].mRunner = chance->mRunner;
            mSituation.mOutCandidates.mEntries[0].mKind = chance->mKind;
            mSituation.mOutCandidates.mEntries[0].mByRelay = chance->mByRelay;
            mSituation.mOutCandidates.mEntries[0].mChancePlay = chance->mUnk24;
            mSituation.mOutCandidates.mNotClose = chance->mNotClose;
            any = true;
            best = chance->mMargin;
            if (chance->mMargin > 0.1f || chance->mKind == OUT_BY_RUN)
                break;
        }
    }
}

// The base of a force the fielder with the ball can make without a throw: the ball is within ten
// feet of it and gets there before the runner. The leading runner first, or -1 for none.
int FieldingPredictor::FindUnassistedForce()
{
    for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(slot);
        if (chance->mKind == OUT_BY_RUN && chance->mForced == 1 && chance->mInTime == 1 &&
            chance->mBallDistance < 120.0f * 120.0f) {
            return chance->mBase;
        }
    }
    return -1;
}

// Finds the two forced runners who can both be put out: of those the ball beats, the pair that leaves
// the most time for the second. A pair that starts with the runner from first counts for 0.1 seconds
// more. The second out may come up to 0.1 seconds late, or 0.3 when lenient is set. Tells the scene
// when there is a pair.
bool FieldingPredictor::FindDoublePlay(OutPair* pair, int lenient)
{
    LivePlayEstimates* estimates = &mSituation.mEstimates;
    if (estimates->mRunnerCount < 2)
        return false;
    int slots[4];
    int count = 0;
    int slotCount = 0;
    OutPair pairs[12];
    for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        RunnerOutChance* chance = estimates->GetOutChance(slot);
        if (chance->mRunner && chance->mForced == 1 && chance->mInTime == 1)
            slots[slotCount++] = slot;
    }
    for (int i = 0; i < slotCount; ++i) {
        int first = slots[i];
        RunnerOutChance* chance = estimates->GetOutChance(first);
        float outTime = chance->mTime;
        for (int j = 0; j < slotCount; ++j) {
            if (j == i)
                continue;
            int second = slots[j];
            if (second > first)
                continue;
            float runTime = estimates->GetRunner(second)->mTime;
            float left = runTime - outTime;
            if (left > 0.0f) {
                float throwTime = EstimateNextThrowTime(estimates->GetRunner(first)->mBase,
                                                        estimates->GetRunner(second)->mBase);
                left -= throwTime;
                float limit = -0.1f;
                if (lenient > 0)
                    limit = -0.3f;
                if (left > limit) {
                    pairs[count].mSlots[0] = first;
                    pairs[count].mMargins[0] = chance->mMargin;
                    pairs[count].mSlots[1] = second;
                    pairs[count].mMargins[1] = left;
                    ++count;
                }
            }
        }
    }
    int best = 0;
    int i;
    for (i = 0; i < count; ++i) {
        if (pairs[i].mSlots[0] == kSlotRunnerFirst) {
            const float bonus = 0.1f;
            pairs[i].mMargins[1] += bonus;
        }
    }
    float most = -99.0f;
    for (i = 0; i < count; ++i) {
        if (pairs[i].mMargins[1] > most) {
            most = pairs[i].mMargins[1];
            best = i;
        }
    }
    if (count > 0) {
        *pair = pairs[best];
        cDoublePlayPossibleEvent event;
        int firstBase = estimates->GetRunner(pair->mSlots[0])->mBase;
        int secondBase = estimates->GetRunner(pair->mSlots[1])->mBase;
        event.SetBases(firstBase, secondBase);
        event.SetMargin(pair->mMargins[1]);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        return true;
    }
    return false;
}

// Works out what the ball will do from now on: how it moves, where it stops, comes down, hits
// something in the ballpark or goes over the wall, and where and when it can be caught. Last it
// picks the spot where a fielder waits for a ball that peaks above 10 feet and does not come down
// too flat; the throwing practice does not ask for either. A ball that goes over the wall before
// it lands gets the point of the wall nearest to its landing when that is within 6 feet, else the
// place where it is 2 frames before it goes over. Any other ball gets the place where it hits
// something in the ballpark before it lands, or a spot 5 feet short of where it lands.
void FieldingPredictor::PredictBall()
{
    cBallActor* ball = mBall;
    mPredictions.mVelocity = ball->GetVelocityAfter(0.0f);
    mPredictions.mSpeed = Length(mPredictions.mVelocity);
    if (mPredictions.mSpeed > 12.0f)
        mPredictions.mDirection = Normalize(mPredictions.mVelocity);
    mPredictions.mTime = mScene->GetFrameTime();
    mPredictions.mFlightTime = ball->GetFlightTime();
    mPredictions.mStopTime = ball->FindNextEventTime(FLIGHT_STOPPED, ball->mFlightTime);
    if (mPredictions.mStopTime > 0.0f) {
        mPredictions.mStopTime -= ball->mFlightTime;
        mPredictions.mStopPoint = ball->GetPositionAfter(mPredictions.mStopTime);
        mPredictions.mStopTime += mScene->GetFrameTime();
    } else {
        const float longest = 25.0f;
        mPredictions.mStopPoint = ball->GetPositionAfter(longest);
    }
    mPredictions.mBallEventTime =
        ball->FindNextEventTime(FLIGHT_BALLPARK, mPredictions.mFlightTime);
    if (mPredictions.mBallEventTime > 0.0f) {
        mPredictions.mBallEventTime -= mPredictions.mFlightTime;
        mPredictions.mBallEventPoint = ball->GetPositionAfter(mPredictions.mBallEventTime);
        mPredictions.mBallEventTime += mScene->GetFrameTime();
    } else {
        mPredictions.mBallEventPoint = gZeroCoord3;
    }
    mPredictions.mGroundTime = ball->FindNextEventTime(FLIGHT_GROUND, mPredictions.mFlightTime);
    if (mPredictions.mGroundTime > 0.0f) {
        mPredictions.mGroundTime -= mPredictions.mFlightTime;
        mPredictions.mGroundPoint = ball->GetPositionAfter(mPredictions.mGroundTime);
        mPredictions.mGroundTime += mScene->GetFrameTime();
    } else {
        mPredictions.mGroundPoint = mPredictions.mStopPoint;
    }
    if (mSituation.mUnk0 == 1 && ball->mAction == BALL_HIT)
        mPredictions.mPeakHeight = ball->GetPeakHeight();
    else
        mPredictions.mPeakHeight = -12.0f;
    if (mSituation.mUnk0 == 1 && ball->mAction == BALL_HIT) {
        mPredictions.mOverWallTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, ball->mFlightTime);
        if (mPredictions.mOverWallTime > 0.0f) {
            mPredictions.mOverWallTime -= mPredictions.mFlightTime;
            mPredictions.mOverWallPoint = ball->GetPositionAfter(mPredictions.mOverWallTime);
            mPredictions.mOverWallTime += mScene->GetFrameTime();
        } else {
            mPredictions.mOverWallPoint = gZeroCoord3;
        }
    } else {
        mPredictions.mOverWallTime = -1.0f;
        mPredictions.mOverWallPoint = gZeroCoord3;
    }
    mPredictions.mHighCatchTime = -1.0f;
    mPredictions.mHighCatchPoint = gZeroCoord3;
    mPredictions.mLowCatchTime = -1.0f;
    mPredictions.mLowCatchPoint = gZeroCoord3;
    mPredictions.mFiveFeetTime = -1.0f;
    mPredictions.mFiveFeetPoint = gZeroCoord3;
    if (mSituation.mUnk0 == 1 && ball->mAction == BALL_HIT) {
        float highTime = ball->GetTimeUntilBelowTenFeet();
        if (highTime > 0.0f && highTime < ball->GetRemainingTime()) {
            mPredictions.mHighCatchPoint = ball->GetPositionAfter(highTime);
            mPredictions.mHighCatchTime = mPredictions.mTime + highTime;
            float lowTime = ball->GetTimeUntilBelowSixFeet();
            if (lowTime > 0.0f && lowTime < ball->GetRemainingTime()) {
                mPredictions.mLowCatchPoint = ball->GetPositionAfter(lowTime);
            } else {
                lowTime = ball->GetRemainingTime();
                mPredictions.mLowCatchPoint = ball->GetPositionAfter(lowTime);
            }
            mPredictions.mLowCatchTime = mPredictions.mTime + lowTime;
        }
        float tenFeetTime = ball->GetTimeUntilBelowTenFeetAgain();
        if (tenFeetTime > 0.0f && tenFeetTime < ball->GetRemainingTime()) {
            mPredictions.mTenFeetPoint = ball->GetPositionAfter(tenFeetTime);
            mPredictions.mTenFeetTime = mPredictions.mTime + tenFeetTime;
        } else {
            mPredictions.mTenFeetPoint = gZeroCoord3;
            mPredictions.mTenFeetTime = -1.0f;
        }
        float fiveFeetTime = ball->GetTimeUntilBelowFiveFeet();
        if (fiveFeetTime > 0.0f && fiveFeetTime < ball->GetRemainingTime()) {
            mPredictions.mFiveFeetPoint = ball->GetPositionAfter(fiveFeetTime);
            mPredictions.mFiveFeetTime = mPredictions.mTime + fiveFeetTime;
        } else {
            COORD3 end = ball->GetPositionAfter(ball->GetRemainingTime());
            if (end.y < 72.0f) {
                mPredictions.mFiveFeetPoint = end;
                mPredictions.mFiveFeetTime = mPredictions.mTime + ball->GetRemainingTime();
            } else {
                mPredictions.mFiveFeetPoint = gZeroCoord3;
                mPredictions.mFiveFeetTime = -1.0f;
            }
        }
    }
    if (mSituation.mUnk0 == 1 && ball->mAction == BALL_HIT) {
        const float highest = 120.0f;
        const float flat = 0.22f;
        COORD3 offset = gZeroCoord3;
        bool found = false;
        bool atWall = false;
        float time = 0.0f;
        float slope = 1.0f;
        if (mPredictions.mGroundTime > 0.0f) {
            float landTime = mPredictions.mGroundTime - mScene->GetFrameTime();
            COORD3 way = ball->GetVelocityAfter(landTime);
            way = Normalize(way);
            float drop = Abs(way.y);
            float run = FlatLength(way);
            if (run > 0.1f)
                slope = drop / run;
            else
                slope = 10.0f;
        }
        if (mScene->mMode == 9 || (mPredictions.mPeakHeight > highest && slope > flat)) {
            if (mPredictions.mOverWallTime > 0.0f
                && (mPredictions.mOverWallTime < mPredictions.mGroundTime
                    || mPredictions.mGroundTime < 0.0f)) {
                time = mPredictions.mOverWallTime - 2.0f / 60.0f;
                found = true;
                cCollider* collider = mScene->mCollider;
                if (collider) {
                    float caughtUpTime =
                        ball->FindNextEventTime(FLIGHT_CAUGHT_UP, mPredictions.mFlightTime);
                    if (mPredictions.mGroundTime > 0.0f || caughtUpTime > 0.0f) {
                        COORD3 landing = mPredictions.mGroundPoint;
                        landing.y = 0.0f;
                        COORD3 wall = gZeroCoord3;
                        float distance = collider->FindNearestWallPoint(&landing, &wall);
                        const float near = 72.0f;
                        if (distance < near) {
                            wall.y = 0.0f;
                            atWall = true;
                            mPredictions.mWaitPoint = wall;
                        }
                    }
                }
            }
            if (!found && mPredictions.mBallEventTime > 0.0f && mPredictions.mGroundTime > 0.0f
                && mPredictions.mBallEventTime < mPredictions.mGroundTime) {
                time = mPredictions.mBallEventTime;
                found = true;
            }
            if (!found && mPredictions.mGroundTime > 0.0f) {
                time = mPredictions.mGroundTime;
                found = true;
                float landTime = time - mScene->GetFrameTime();
                COORD3 way = Normalize(ball->GetVelocityAfter(landTime));
                const float back = 60.0f;
                offset = Scale(way, back);
                offset.y = 0.0f;
            }
        }
        if (found == true) {
            mPredictions.mWaitTime = time;
            float landTime = time - mScene->GetFrameTime();
            if (!atWall) {
                COORD3 spot = Subtract(ball->GetPositionAfter(landTime), offset);
                spot.y = 0.0f;
                mPredictions.mWaitPoint = spot;
                gWallPlay = 0;
            } else {
                gWallPlay = 1;
            }
        } else {
            mPredictions.mWaitTime = mScene->GetFrameTime() - 1.0f / 60.0f;
            mPredictions.mWaitPoint = gZeroCoord3;
        }
    }
}

// Rolls how long each fielder takes to react to the ball: 0.3 seconds for the pitcher and 0.1 for
// a team that a user runs. For the others it depends on the ball. One that peaks under 15 feet is
// fast when it comes down more than 128 feet from home, else slow, and it passes a fielder when
// its line runs within 20 feet of them. Once it passes one, it counts as passing the rest too. A
// better range rating shortens the delay. When the ball was not just hit there is no delay. All but
// the pitcher and the catcher also get an extra delay of 0.05 to 0.15 seconds.
void FieldingPredictor::RollReactionDelays()
{
    for (cPositionIterator it(mScene, POSITIONS_BEHIND_BATTERY);
         it.GetPosition() != cPositionIterator::END; ++it) {
        FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
#line 1625 "/mvp2004/source/common/ai/fielder/liveplayenum.cpp"
        record.mUnk50 = mScene->RandomFloat(0.1f, __FILE__, __LINE__) + 0.05f;
    }
    int slowBall = 0;
    if (mSituation.mUnk0 == 1) {
        const float high = 180.0f;
        float distance = GroundLengthSquared(mPredictions.mGroundPoint);
        cBallReaction reaction(slowBall);
        if (mPredictions.mPeakHeight < high) {
            const float far = 1536.0f * 1536.0f;
            if (distance > far)
                reaction.mFastBall = 1;
            else
                reaction.mSlowBall = 1;
        }
        cBallActor* ball = mBall;
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            if (it.GetPosition() == INFIELD_PITCHER) {
                record.mUnk54 = 0.3f;
            } else if (IsUserFielding() == 1) {
                record.mUnk54 = 0.1f;
            } else {
                cPlayer* fielder = GetDefender(it.GetPosition());
                COORD3 from = Flatten(ball->mPosition);
                COORD3 to = mPredictions.mGroundPoint;
                COORD3 way = Subtract(to, from);
                COORD3 here = Flatten(fielder->mPosition);
                float length = GroundLengthSquared(way);
                if (length > 0.0f) {
                    float share = DotProduct(Subtract(here, from), way);
                    const float near = 240.0f * 240.0f;
                    share /= length;
                    COORD3 nearest = Add(from, Scale(way, share));
                    float distance = FlatLengthSquared(Subtract(here, nearest));
                    if (distance < near)
                        reaction.mPassingBall = 1;
                }
                record.mUnk54 = fielder->RollReactionDelay(&reaction);
            }
            cPlayer* fielder = GetDefender(it.GetPosition());
            const float leastScale = 0.5f;
            const float mostScale = 1.0f;
            const float leastSpread = 0.25f;
            const float mostSpread = 0.5f;
            float range = fielder->mRange;
            float least = (1.0f - range) * (mostScale - leastScale) + leastScale;
            float spread = (1.0f - range) * (mostSpread - leastSpread) + leastSpread;
#line 1714
            float scale = mScene->RandomFloat(spread, __FILE__, __LINE__) + least;
            record.mUnk54 *= scale;
        }
    } else {
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it)
            (mPredictions.mPositions + it.GetPosition())->mUnk54 = 0.0f;
    }
}

// Works out which fielders can catch the ball in the air. They try for it at six feet first and
// then at ten, and nobody can once it is over the wall by then. When it hits something in the
// ballpark or goes over the wall between the two, the lower point moves to just before that. If
// anybody can, the fielders are put in order of when they get there.
void FieldingPredictor::PredictCatches()
{
    if (mPredictions.mHighCatchTime > 0.0f) {
        cBallActor* ball = mBall;
        int cut = 0;
        bool gone = false;
        const float early = 0.01f;
        float eventTime = mPredictions.mBallEventTime;
        if (eventTime > 0.0f && mPredictions.mHighCatchTime < eventTime
            && mPredictions.mLowCatchTime > eventTime) {
            mPredictions.mLowCatchTime = eventTime - early;
            mPredictions.mLowCatchPoint =
                ball->GetPositionAfter(mPredictions.mLowCatchTime - mScene->GetFrameTime());
            cut = 1;
        }
        eventTime = mPredictions.mOverWallTime;
        if (eventTime > 0.0f && mPredictions.mHighCatchTime < eventTime
            && mPredictions.mLowCatchTime > eventTime) {
            mPredictions.mLowCatchTime = eventTime - early;
            mPredictions.mLowCatchPoint =
                ball->GetPositionAfter(mPredictions.mLowCatchTime - mScene->GetFrameTime());
            cut = 1;
        } else if (eventTime > 0.0f && mPredictions.mHighCatchTime > eventTime) {
            gone = true;
        }
        int count = 0;
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* fielder = GetDefender(it.GetPosition());
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            record.mUnk14 = -1.0f;
            COORD3 way = Scale(
                ball->GetVelocityAfter(mPredictions.mLowCatchTime - mScene->GetFrameTime()), -1.0f);
            float heading = GetHeading(way);
            float fielderTime =
                fielder->GetFieldingTime(mPredictions.mLowCatchPoint, &mPredictions.mLowCatchPoint,
                                         3, 10, 0, &heading);
            float time = mScene->GetFrameTime() + record.mUnk54 + fielderTime;
            if (time <= mPredictions.mLowCatchTime && !gone) {
                record.mUnk0 = 1;
                count++;
                record.mUnk14 = time;
                record.mUnk4 = cut;
                record.mUnk8 = mPredictions.mLowCatchPoint;
                record.mUnk18 = mPredictions.mLowCatchTime;
            } else {
                way = Scale(
                    ball->GetVelocityAfter(mPredictions.mHighCatchTime - mScene->GetFrameTime()),
                    -1.0f);
                float heading = GetHeading(way);
                time = mScene->GetFrameTime() + record.mUnk54
                    + fielder->GetFieldingTime(mPredictions.mHighCatchPoint,
                                               &mPredictions.mHighCatchPoint, 3, 10, 0, &heading);
                if (time <= mPredictions.mHighCatchTime && !gone) {
                    record.mUnk14 = time;
                    record.mUnk0 = 1;
                    record.mUnk4 = 0;
                    count++;
                    record.mUnk8 = mPredictions.mHighCatchPoint;
                    record.mUnk18 = mPredictions.mHighCatchTime;
                } else {
                    record.mUnk0 = 0;
                    record.mUnk4 = 0;
                    record.mUnk14 = -1.0f;
                    record.mUnk18 = -1.0f;
                    record.mUnk8 = gZeroCoord3;
                }
            }
        }
        if (count > 0) {
            mPredictions.mUnk0 = 1;
            cPositionIterator it(mScene, POSITIONS_FIELDERS);
            for (it.Restart(POSITIONS_FIELDERS); it.GetPosition() != cPositionIterator::END;
                 ++it) {
                (mPredictions.mUnk4B4 + it.GetPosition())->mSlot = it.GetPosition();
                if ((mPredictions.mPositions + it.GetPosition())->mUnk14 > 0.0f)
                    (mPredictions.mUnk4B4 + it.GetPosition())->mScore =
                        (mPredictions.mPositions + it.GetPosition())->mUnk14;
                else
                    (mPredictions.mUnk4B4 + it.GetPosition())->mScore =
                        mScene->GetFrameTime() + 21.0f;
            }
            qsort(mPredictions.mUnk4B4, 9, sizeof(LivePlayRank), CompareLivePlayScores);
            for (it.Restart(POSITIONS_FIELDERS); it.GetPosition() != cPositionIterator::END; ++it)
                mPredictions.mPositions[(mPredictions.mUnk4B4 + it.GetPosition())->mSlot].mUnk1C =
                    it.GetPosition();
        }
    } else {
        mPredictions.mUnk0 = 0;
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            record.mUnk0 = 0;
            record.mUnk14 = -1.0f;
            record.mUnk18 = -1.0f;
            record.mUnk8 = gZeroCoord3;
        }
    }
}

// Restarts the predictions for each fielder.
void FieldingPredictor::ResetPositions()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mPredictions.mPositions[it.GetPosition()].Reset();
}

// Finds where the ball passes nearest to each fielder, between its first catch height and the
// place where it hits something in the ballpark, goes over the wall or stops, and puts the
// fielders in order of how near that is. A fielder whose nearest point is at either end of that
// stretch gets no point and a distance of -1, which puts them before the others. With no more than
// 0.1 seconds of it left, everybody gets the point where the ball is.
void FieldingPredictor::RankByNearestPoint()
{
    cBallActor* ball = mBall;
    float start = 0.0f;
    float end = ball->GetRemainingTime();
    if (mPredictions.mHighCatchTime > mScene->GetFrameTime())
        start = mPredictions.mHighCatchTime - mScene->GetFrameTime();
    if (mPredictions.mBallEventTime > 0.0f)
        end = mPredictions.mBallEventTime - mScene->GetFrameTime();
    else if (mPredictions.mOverWallTime > 0.0f)
        end = mPredictions.mOverWallTime - mScene->GetFrameTime();
    cPositionIterator it(mScene, POSITIONS_FIELDERS);
    if (end > 0.1f) {
        for (; it.GetPosition() != cPositionIterator::END; ++it) {
            COORD3 here = GetDefender(it.GetPosition())->mPosition;
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            record.mArrivalTime =
                ball->FindNearestTime(here, start, end, &record.mPosition, &record.mUnk30);
            if (record.mArrivalTime == start || record.mArrivalTime == end) {
                record.mArrivalTime = -1.0f;
                record.mPosition = gZeroCoord3;
                record.mUnk30 = -1.0f;
            } else {
                record.mArrivalTime += mScene->GetFrameTime();
            }
        }
    } else {
        for (; it.GetPosition() != cPositionIterator::END; ++it) {
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            record.mPosition = ball->GetPositionAfter(0.0f);
            record.mArrivalTime = start;
            record.mArrivalTime += mScene->GetFrameTime();
        }
    }
    for (it.Restart(POSITIONS_FIELDERS); it.GetPosition() != cPositionIterator::END; ++it) {
        (mPredictions.mUnk3DC + it.GetPosition())->mSlot = it.GetPosition();
        (mPredictions.mUnk3DC + it.GetPosition())->mScore =
            (mPredictions.mPositions + it.GetPosition())->mUnk30;
    }
    qsort(mPredictions.mUnk3DC, 9, sizeof(LivePlayRank), CompareLivePlayScores);
    for (int i = 0; i < 9; ++i)
        (mPredictions.mPositions + mPredictions.mUnk3DC[i].mSlot)->mUnk34 = i;
}

// Works out where a fielder can meet the ball while it is low enough to catch, and whether
// that is in the air. When it is not, it also works out whether being a second quicker would do.
// Last it says whether they are late by less than a second.
void FieldingPredictor::FindMeetingPoint(cBallActor* ball, cPlayer* fielder,
                                         const CatchWindows* windows, BallMeetingPoint* meeting)
{
    meeting->mInAir = 0;
    FindEarliestMeeting(ball, fielder, windows, meeting);
    if (meeting->mFound) {
        meeting->mInAir = HasTimeBeforeBallEvent(meeting->mTime);
        if (!meeting->mInAir) {
            meeting->mNearlyInAir = 0;
            float quicker = meeting->mTime - 1.0f;
            quicker = MAX(quicker, 0.0f);
            if (HasTimeBeforeBallEvent(quicker))
                meeting->mNearlyInAir = 1;
        }
    }
    meeting->mNearlyInTime = 0;
    if (meeting->mMargin < 0.0f && meeting->mMargin > -1.0f)
        meeting->mNearlyInTime = 1;
}

// Predicts where and when each fielder can first get to the ball, on their feet or with a dive, and
// ranks them by that. First, on a ball that was just hit, it changes some of the delays before the
// fielders react, if the pitcher has one. When the ball is less than 96 feet from home plate after
// three seconds the pitcher and the catcher start at once. Else a pitcher it passes within five
// feet of waits 0.1 seconds and one it passes by more than 20 feet two seconds, and the first
// baseman waits 0.4 when it passes them by more than 26 feet. The delays count in the predictions,
// and so does the time a pitcher in animation 5 still needs before they can run.
//
// A fielder who would be less than a second late, or that much too late for a catch in the air, is
// also tried with a dive. isNearHome is for a ball that was just hit and is still near home plate:
// an infielder may then dive where they could also catch the ball standing, or for a ball that has
// come down, and a dive they fail to roll still sends them to the same spot on their feet. Without
// it the roll comes first, but for a user's fielder on a ball that was just hit, and only an
// infielder it saves over two seconds dives for a ball that has come down.
//
// When the user plays the field, and not in the automatic mode, a ball that was just hit and that
// no infielder can cut off gets infielders who are too late as well: each one with less than a
// second to spare whom it passes within 50 feet, low enough to reach, makes for the nearest point
// of its path. If the ball gets to the one it passes closest later than to another, the others
// count as 0.9 seconds later than they are. ignoreUser treats the fielders as the computer's.
//
// A hurt fielder comes last, and when the ball has hit somebody the pitcher goes before a first
// baseman who is just ahead of them at the top.
void FieldingPredictor::PredictPickups(int isNearHome, int ignoreUser)
{
    mSituation.mUnk50 = 0;
    cBallActor* ball = mBall;
    int byUser = !ignoreUser && IsUserFielding() && !IsSceneOptionMode2();
    if (mPredictions.mPositions[INFIELD_PITCHER].mUnk54 > 0.0f && mSituation.mUnk0 == 1) {
        const float near = 60.0f;
        const float far = 240.0f;
        const float slowest = 2.0f;
        const float quickest = 0.1f;
        const float shortHit = 1152.0f;
        bool isShort = false;
        COORD3 end = ball->GetPositionAfter(3.0f);
        float distance = Length(Subtract(end, kBasePositions[BASE_HOME]));
        COORD3 way = Subtract(mPredictions.mPositions[INFIELD_PITCHER].mPosition,
                              GetDefender(INFIELD_PITCHER)->mPosition);
        way.y = 0.0f;
        float miss = Length(way);
        if (distance < shortHit) {
            isShort = true;
            mPredictions.mPositions[INFIELD_PITCHER].mUnk54 = 0.0f;
            mPredictions.mPositions[INFIELD_CATCHER].mUnk54 = 0.0f;
        } else if (miss < near) {
            mPredictions.mPositions[INFIELD_PITCHER].mUnk54 = quickest;
        } else if (miss > far) {
            mPredictions.mPositions[INFIELD_PITCHER].mUnk54 = slowest;
        }
        const float wide = 312.0f;
        if (mPredictions.mPositions[INFIELD_FIRSTBASE].mUnk30 > wide && !isShort)
            mPredictions.mPositions[INFIELD_FIRSTBASE].mUnk54 = 0.4f;
    }
    CatchWindows windows;
    windows.mBeforeBallpark = 0;
    if (byUser)
        windows.mBeforeBallpark = 1;
    FindCatchWindows(ball, mScene, &windows);
    cPositionIterator it(mScene, POSITIONS_FIELDERS);
    for (; it.GetPosition() != cPositionIterator::END; ++it) {
        bool infielder = IsOutsideOutfield(it.GetPosition());
        int slot = it.GetPosition();
        cPlayer* fielder = GetDefender(slot);
        FielderPositionRecord& record = mPredictions.mPositions[slot];
        if (mSituation.mHurtFielder == fielder && mSituation.mUnk64 == 1)
            continue;
        float busy = 0.0f;
        if (slot == INFIELD_PITCHER && IsAnimationCode5(fielder, 0)) {
            cAnimationState end;
            end.mFlags = 0;
            fielder->mNodes618[0]->PlayAhead(&end, 0x2D9F492A, gLeaveCurrentEvent, &busy, 0);
        }
        windows.mDelay = record.mUnk54 + busy;
        windows.mMode = kPaceSprint;
        int dive = 1;
        if (!byUser || mSituation.mUnk0 != 1) {
            dive = fielder->CanDive(byUser, 0, 0, 0);
            if (dive && !isNearHome)
                dive = fielder->RollDive();
        }
        BallMeetingPoint meeting;
        windows.mMode = kPaceSprint;
        FindMeetingPoint(ball, fielder, &windows, &meeting);
        record.mUnk58 = kPaceSprint;
        record.mUnk38 = meeting.mPoint;
        record.mUnk44 = meeting.mTime + mScene->GetFrameTime();
        record.mUnk4C = meeting.mInAir;
        if (!dive)
            continue;
        if (meeting.mInAir && (!infielder || !isNearHome))
            continue;
        if (!meeting.mNearlyInTime && !meeting.mNearlyInAir)
            continue;
        windows.mMode = kPaceAllOut;
        BallMeetingPoint diving;
        FindMeetingPoint(ball, fielder, &windows, &diving);
        bool sooner = meeting.mTime > diving.mTime + 2.0f;
        if (!diving.mInAir && (!infielder || (!isNearHome && !sooner)))
            continue;
        COORD3 velocity = ball->GetVelocityAfter(diving.mTime);
        float speed = DotProduct(velocity, velocity);
        float heading = GetHeading(Negate(velocity));
        if (fielder->CanDive(byUser, &diving.mPoint, &heading, &speed)) {
            int pace = kPaceAllOut;
            if (isNearHome && !fielder->RollDive())
                pace = kPaceSprint;
            record.mUnk58 = pace;
            record.mUnk38 = diving.mPoint;
            record.mUnk44 = diving.mTime + mScene->GetFrameTime();
            record.mUnk4C = diving.mInAir;
        }
    }
    if (byUser && mSituation.mUnk0 == 1) {
        bool intercepted = false;
        for (it.Restart(POSITIONS_INFIELD); it.GetPosition() != cPositionIterator::END; ++it) {
            FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
            if (record.mUnk44 <= record.mArrivalTime)
                intercepted = true;
        }
        if (!intercepted) {
            const float gap = 0.01f;
            float nearest = 9999999.0f;
            float soonest = 9999999.0f;
            float second = -1.0f;
            for (it.Restart(POSITIONS_INFIELD); it.GetPosition() != cPositionIterator::END; ++it) {
                FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
                if (record.mArrivalTime >= 0.0f
                    && record.mPosition.y
                        < GetDefender(it.GetPosition())->GetFieldingTuning()->GetReachHeight()) {
                    const float reach = 600.0f;
                    if (record.mUnk30 < reach) {
                        if (record.mUnk30 < nearest)
                            nearest = record.mUnk30;
                        if (record.mArrivalTime < soonest)
                            soonest = record.mArrivalTime;
                    }
                }
            }
            for (it.Restart(POSITIONS_INFIELD); it.GetPosition() != cPositionIterator::END; ++it) {
                FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
                if (nearest == record.mUnk30 && soonest != record.mArrivalTime)
                    second = record.mArrivalTime + gap;
            }
            for (it.Restart(POSITIONS_INFIELD); it.GetPosition() != cPositionIterator::END; ++it) {
                FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
                if (record.mUnk44 > record.mArrivalTime && record.mArrivalTime >= 0.0f
                    && record.mPosition.y
                        < GetDefender(it.GetPosition())->GetFieldingTuning()->GetReachHeight()) {
                    const float reach = 600.0f;
                    if (record.mUnk30 < reach) {
                        cPlayer* fielder = GetDefender(it.GetPosition());
                        float left = record.mArrivalTime - mScene->GetFrameTime();
                        float time = fielder->GetFieldingTime(record.mPosition, &record.mPosition,
                                                              kPaceSprint, 10, 0, 0);
                        const float late = 1.0f;
                        if (left < time + late) {
                            bool set = false;
                            if (nearest == record.mUnk30 && soonest != record.mArrivalTime) {
                                record.mUnk44 = record.mArrivalTime;
                                record.mUnk38 = record.mPosition;
                                mSituation.mUnk50 = 1;
                                set = true;
                            }
                            if (!set) {
                                if (second > 0.0f)
                                    record.mUnk44 += 0.9f;
                                else
                                    record.mUnk44 = record.mArrivalTime;
                                record.mUnk38 = record.mPosition;
                                mSituation.mUnk50 = 1;
                            }
                        }
                    }
                }
            }
        }
    }
    for (it.Restart(POSITIONS_FIELDERS); it.GetPosition() != cPositionIterator::END; ++it) {
        FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
        LivePlayRank& rank = mPredictions.mUnk448[it.GetPosition()];
        COORD3 here = GetDefender(it.GetPosition())->mPosition;
        if (mSituation.mHurtFielder && mSituation.mUnk64 == 1
            && mSituation.mHurtFielder->mInt460 == it.GetPosition()) {
            rank.mSlot = it.GetPosition();
            rank.mDistance = FEET_SQUARED(999.0f);
            rank.mScore = mScene->GetFrameTime() + 999.0f;
        } else {
            rank.mSlot = it.GetPosition();
            rank.mDistance = FlatLengthSquared(Subtract(record.mUnk38, here));
            rank.mScore = record.mUnk44;
        }
    }
    qsort(mPredictions.mUnk448, 9, sizeof(LivePlayRank), CompareLivePlayScoresAndDistances);
    if (mScene->mBall->mFlagBits.mHitSomebody && mPredictions.mUnk448[0].mSlot == INFIELD_FIRSTBASE
        && mPredictions.mUnk448[1].mSlot == INFIELD_PITCHER) {
        LivePlayRank first = mPredictions.mUnk448[0];
        mPredictions.mUnk448[0] = mPredictions.mUnk448[1];
        mPredictions.mUnk448[1] = first;
    }
    for (int i = 0; i < 9; ++i) {
        FielderPositionRecord& record = mPredictions.mPositions[mPredictions.mUnk448[i].mSlot];
        record.mUnk48 = i;
        if (record.mUnk4C == 1) {
            if (!mPredictions.mUnk4)
                mPredictions.mUnk58C = record.mUnk38;
            mPredictions.mUnk4 = 1;
        }
    }
    mScene->mUnk700->mFielderAI->ForgetBaseTimes();
}

// Works out the runners' choices again, once in each update of the live play.
void FieldingPredictor::UpdateEstimates(int option)
{
    if (mSituation.mEstimates.mUnk2AC.GetUpdate() == mUnk3A6C)
        return;
    mSituation.mEstimates.mUnk2AC.SetUpdate(mUnk3A6C);
    mSituation.mEstimates.Reset();
    mSituation.mEstimates.mTime = mScene->GetFrameTime();
    ForecastRunners(option);
    EstimateThrowTimes(option);
    EstimateCoverTimes(option);
    EstimateHolderRunTimes(option);
    EstimateOutChances(option);
}

// Works out which base each runner makes for and when they get there. It leaves out runners who are
// done, are not in the play or have been given a base. A runner is bound for the base they are
// forced to, or else the one they run to. A runner who stands on that base is bound for the next.
void FieldingPredictor::ForecastRunners(int)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    mSituation.mEstimates.mRunnerCount = 0;
    mSituation.mEstimates.mUnk18 = 0;
    for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        RunnerForecast* forecast = mSituation.mEstimates.GetRunner(slot);
        cPlayer* runner = mScene->GetPlayer(slot);
        if (!runner)
            continue;
        cPlayerRunner* movement = runner;
        if (movement->mFlag04_2 || movement->IsDoneRunning() == 1 || !movement->IsLiveRunner() ||
            movement->mInt40 != -1)
            continue;
        forecast->mPlayer = runner;
        mSituation.mEstimates.mRunnerCount++;
        forecast->mLastBase = movement->mTargetBase;
        mSituation.mEstimates.mUnk18++;
        forecast->mForceBase = movement->GetForceBase(0);
        forecast->mBase = movement->GetAdvanceBase();
        if (forecast->mForceBase != -1) {
            forecast->mBase = forecast->mForceBase;
        } else if (forecast->mLastBase == forecast->mBase && movement->mInt3C == forecast->mBase) {
            forecast->mBase++;
            forecast->mBase = MIN(forecast->mBase, BASE_HOME);
        }
        forecast->mTime = runners->EstimateRunnerTime(slot, forecast->mBase);
        if (forecast->mBase <= forecast->mLastBase)
            forecast->mAdvancing = 0;
        else
            forecast->mAdvancing = 1;
        forecast->mOffBase = movement->mInt3C == -1;
        if (forecast->mBase < BASE_HOME)
            forecast->mNextBase = forecast->mBase + 1;
        else
            forecast->mNextBase = BASE_HOME;
        forecast->mNextTime = runners->EstimateRunnerTime(slot, forecast->mNextBase);
        if (forecast->mAdvancing == 0 && forecast->mForceBase == forecast->mBase)
            forecast->mNextTime += 2.0f * runners->EstimateRunnerTime(slot, forecast->mForceBase);
        float progress = -1.0f;
        int current = -1;
        int next = -1;
        runners->GetBaseProgress(slot, &progress, &current, &next);
        if (forecast->mAdvancing == 0)
            progress = 1.0f - progress;
        forecast->mProgress = progress;
        if (forecast->mAdvancing == 0 && forecast->mForceBase == -1 && forecast->mProgress > 0.95f) {
            float heading = HeadingTo(runner->mPosition, kBasePositions[forecast->mBase]);
            float turn = GetAngleApart(heading, runner->mNodes618[0]->GetHeading());
            if (turn > 1.5707964f) {
                const float turnTime = 0.5f;
                forecast->mTime = turnTime;
            }
        }
    }
}

// The highest-numbered runner slot with an eligible player, or -1 when there is none.
int FieldingPredictor::FindLastEligibleRunnerSlot()
{
    for (int slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        if (mSituation.mEstimates.GetRunner(slot)->mPlayer)
            return slot;
    }
    return -1;
}

// Sorts base choices by their evaluation rank.
int CompareLivePlayBaseRanks(const void* left, const void* right)
{
    const LivePlayBaseRank* a = (const LivePlayBaseRank*)left;
    const LivePlayBaseRank* b = (const LivePlayBaseRank*)right;
    int difference = a->mRank - b->mRank;
    if (difference < 0)
        return -1;
    if (difference > 0)
        return 1;
    return 0;
}

// Works out how long the ball takes to each base when the fielder who has it throws it there. It
// allows for the throwing animation, and compares the straight throw with one by way of the fielder
// placed for a relay.
void FieldingPredictor::EstimateThrowTimes(int)
{
    cBallActor* ball = mBall;
    cPlayer* holder = ball->mAttachedPlayer;
    float time = 0.0f;
    if (!holder)
        time = mFielderAI->FindBallHolder(&holder, 0, -1);
    int holderSlot = holder->mInt460;
    LivePlayBaseRank throws[NUM_BASES];
    int i;
    for (i = 0; i < NUM_BASES; ++i) {
        COORD3 target = kBasePositions[i];
        target.y += holder->GetFieldingTuning()->GetThrowTargetHeight();
        throws[i].mRank = mFielderAI->ChooseThrowAnimation(holder, target, i, 1, 0);
        throws[i].mBase = i;
    }
    qsort(throws, NUM_BASES, sizeof(LivePlayBaseRank), CompareLivePlayBaseRanks);
    int first = throws[0].mBase;
    COORD3 target = kBasePositions[first];
    target.y += holder->GetFieldingTuning()->GetThrowTargetHeight();
    COORD3 lastPoint = gNoCoords;
    float lastSpeed = 0.0f;
    int animation = throws[0].mRank;
    float lastRelease = mFielderAI->EstimateThrowRelease(ball, holder, first, target, 1,
                                                         0, &lastPoint, &lastSpeed);
    for (i = 0; i < NUM_BASES; ++i) {
        int base = throws[i].mBase;
        mSituation.mEstimates.mThrowTimes[base].mRelayTime = 99.0f;
        mSituation.mEstimates.mThrowTimes[base].mDirectTime = 99.0f;
        COORD3 to = kBasePositions[base];
        to.y = holder->GetFieldingTuning()->GetThrowTargetHeight();
        float release = 99.0f;
        COORD3 from = gNoCoords;
        float speed = -1.0f;
        int next = throws[i].mRank;
        if (next != animation) {
            release = mFielderAI->EstimateThrowRelease(ball, holder, base, to, 1, 0, &from, &speed);
            animation = next;
            lastRelease = release;
            lastPoint = from;
            lastSpeed = speed;
        } else {
            release = lastRelease;
            from = lastPoint;
            speed = lastSpeed;
        }
        mSituation.mEstimates.mThrowTimes[base].mRelayTime = 99.0f;
        mSituation.mEstimates.mThrowTimes[base].mDirectTime = 99.0f;
        int relaySlot = -1;
        if (mFielderAI->FindRelayMan(base, holderSlot,
                                     holder->GetFieldingTuning()->GetRelayMinimumDistance(),
                                     &relaySlot, 0) == true) {
            cPlayer* relayMan = GetDefender(relaySlot);
            COORD3 spot = relayMan->mPosition;
            spot.y = holder->GetFieldingTuning()->GetThrowTargetHeight();
            float throwSpeed = holder->GetHardestThrowSpeed(Length(Subtract(from, spot)), speed);
            float flight = ball->GetThrowTime(holder, from, spot, throwSpeed);
            mSituation.mEstimates.mThrowTimes[base].mFirstRelease = release;
            mSituation.mEstimates.mThrowTimes[base].mFirstFlight = flight;
            COORD3 relayPoint = gNoCoords;
            float relaySpeed = 0.0f;
            float relayRelease =
                mFielderAI->GetBaseTossTime(relayMan, base, &relayPoint, &relaySpeed);
            spot = kBasePositions[base];
            spot.y = holder->GetFieldingTuning()->GetThrowTargetHeight();
            throwSpeed =
                relayMan->GetHardestThrowSpeed(Length(Subtract(relayPoint, spot)), relaySpeed);
            flight = ball->GetThrowTime(relayMan, relayPoint, spot, throwSpeed);
            mSituation.mEstimates.mThrowTimes[base].mSecondRelease = relayRelease;
            mSituation.mEstimates.mThrowTimes[base].mSecondFlight = flight;
            mSituation.mEstimates.mThrowTimes[base].mRelayTime =
                mSituation.mEstimates.mThrowTimes[base].mFirstRelease +
                mSituation.mEstimates.mThrowTimes[base].mFirstFlight +
                mSituation.mEstimates.mThrowTimes[base].mSecondRelease +
                mSituation.mEstimates.mThrowTimes[base].mSecondFlight;
        }
        float throwSpeed = holder->GetHardestThrowSpeed(Length(Subtract(from, to)), speed);
        float flight = ball->GetThrowTime(holder, from, to, throwSpeed);
        mSituation.mEstimates.mThrowTimes[base].mDirectRelease = release;
        mSituation.mEstimates.mThrowTimes[base].mDirectFlight = flight;
        mSituation.mEstimates.mThrowTimes[base].mDirectTime =
            mSituation.mEstimates.mThrowTimes[base].mDirectRelease +
            mSituation.mEstimates.mThrowTimes[base].mDirectFlight;
        if (mSituation.mEstimates.mThrowTimes[base].mRelayTime <
            mSituation.mEstimates.mThrowTimes[base].mDirectTime) {
            mSituation.mEstimates.mThrowTimes[base].mTime =
                mSituation.mEstimates.mThrowTimes[base].mRelayTime;
            mSituation.mEstimates.mThrowTimes[base].mByRelay = 1;
            mSituation.mEstimates.mThrowTimes[base].mUnk4 = 1;
            mSituation.mEstimates.mThrowTimes[base].mDirect = 0;
        } else {
            mSituation.mEstimates.mThrowTimes[base].mTime =
                mSituation.mEstimates.mThrowTimes[base].mDirectTime;
            mSituation.mEstimates.mThrowTimes[base].mByRelay = 0;
            mSituation.mEstimates.mThrowTimes[base].mUnk4 = 0;
            mSituation.mEstimates.mThrowTimes[base].mDirect = 1;
        }
    }
}

// Works out when the fielder who covers each base is ready to take a throw there. One who gets
// there after the throw needs only run to the base. A base nobody covers, or the thrower covers,
// has no time of its own: one that was set to a negative time is set to -0.1.
void FieldingPredictor::EstimateCoverTimes(int)
{
    cPlayer* holder = mBall->mAttachedPlayer;
    float time = 0.0f;
    if (!holder)
        time = mFielderAI->FindBallHolder(&holder, 0, -1);
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
        mSituation.mEstimates.mCoverTimes[base].mInTime = 0;
        mSituation.mEstimates.mCoverTimes[base].mLate = 0;
        int slot = mSituation.mBaseAssignments90.GetSlot(base);
        if (slot != -1 && slot != holder->mInt460) {
            COORD3 target = kBasePositions[base];
            target.y += holder->GetFieldingTuning()->GetThrowTargetHeight();
            mSituation.mEstimates.mCoverTimes[base].mSlot = slot;
            cPlayer* cover = GetDefender(slot);
            int option = cover->mInt70 ? cover->mInt70 : 4;
            COORD3 spot = kBasePositions[base];
            COORD3 ball = spot;
            ball.y += cover->GetFieldingTuning()->GetThrowTargetHeight();
            mSituation.mEstimates.mCoverTimes[base].mTime =
                cover->GetFieldingTime(spot, &ball, 3, 10, option, 0);
            if (mSituation.mEstimates.mCoverTimes[base].mTime <
                mSituation.mEstimates.mThrowTimes[base].mTime) {
                mSituation.mEstimates.mCoverTimes[base].mInTime = 1;
            } else {
                mSituation.mEstimates.mCoverTimes[base].mLate = 1;
                mSituation.mEstimates.mCoverTimes[base].mTime = cover->GetRunTime(spot, 3, 6);
            }
        } else if (mSituation.mEstimates.mCoverTimes[base].mTime < 0.0f) {
            mSituation.mEstimates.mCoverTimes[base].mTime = -0.1f;
            mSituation.mEstimates.mCoverTimes[base].mInTime = 0;
        }
    }
}

// Works out how long the fielder who has the ball needs to run to each base, and to the nearest point
// of the path a runner takes there. Within four and a half feet of the base, or three and a half of
// the path, they are there. A place past either end of the path counts as the base itself.
void FieldingPredictor::EstimateHolderRunTimes(int)
{
    cPlayer* holder = mBall->mAttachedPlayer;
    float time = 0.0f;
    if (!holder)
        time = mFielderAI->FindBallHolder(&holder, 0, -1);
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
        COORD3 target = kBasePositions[base];
        COORD3 from = holder->mPosition;
        COORD3 way = Subtract(target, from);
        float distance = GroundLengthSquared(way);
        if (distance < 54.0f * 54.0f)
            mSituation.mEstimates.mRunTimes[base].mBaseTime = 0.0f;
        else
            mSituation.mEstimates.mRunTimes[base].mBaseTime = holder->GetTimeToBase(base, 4, 6);
        mSituation.mEstimates.mRunTimes[base].mBaseTime += time;
        int previous = base == BASE_FIRST ? BASE_HOME : base - 1;
        COORD3 start = kBasePositions[previous];
        COORD3 end = kBasePositions[base];
        COORD3 path = Subtract(end, start);
        float share = DotProduct(Subtract(from, start), Subtract(end, start));
        share /= FlatDistanceSquared(start, end);
        if (share < 0.0f || share > 1.0f)
            share = 1.0f;
        target = Add(start, Scale(path, share));
        distance = FlatDistanceSquared(from, target);
        if (distance < 42.0f * 42.0f)
            mSituation.mEstimates.mRunTimes[base].mPathTime = 0.0f;
        else
            mSituation.mEstimates.mRunTimes[base].mPathTime = holder->GetRunTime(target, 4, 6);
        mSituation.mEstimates.mRunTimes[base].mPathPoint = target;
        mSituation.mEstimates.mRunTimes[base].mPathShare = share;
        mSituation.mEstimates.mRunTimes[base].mPathTime += time;
    }
}

// How soon the ball can be at a base, or -1 for no base. It is the sooner of a throw, once somebody
// is there to take it, and the holder's own run. When a runner who is not forced makes for the base
// and has not passed the holder's point on the path yet, the holder may cut them off there. byRun
// gets whether the run is the sooner and toPath whether it is a run to the path.
float FieldingPredictor::EstimateBallTime(int base, int* byRun, int* toPath)
{
    float time = -1.0f;
    if (base != -1) {
        float throwTime = mSituation.mEstimates.mThrowTimes[base].mTime;
        float runTime = mSituation.mEstimates.mRunTimes[base].mBaseTime;
        int inTime = mSituation.mEstimates.mCoverTimes[base].mInTime;
        int late = mSituation.mEstimates.mCoverTimes[base].mLate;
        for (ePlayerSlot slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
            RunnerForecast* runner = mSituation.mEstimates.GetRunner(slot);
            if (runner->mPlayer && runner->mBase == base && runner->mForceBase == -1) {
                COORD3 point = mSituation.mEstimates.mRunTimes[base].mPathPoint;
                if (FlatDistanceSquared(point, kBasePositions[base]) <=
                    FlatDistanceSquared(runner->mPlayer->mPosition, kBasePositions[base])) {
                    float runnerTime = runner->mPlayer->GetRunTime(point, 3, 5);
                    float pathTime = mSituation.mEstimates.mRunTimes[base].mPathTime;
                    const float lead = 0.15f;
                    if (runnerTime > pathTime - lead && pathTime < runTime) {
                        runTime = pathTime;
                        *toPath = 1;
                    }
                }
                break;
            }
        }
        if (inTime == 0 && late == 0)
            throwTime = 99.0f;
        else if (late == 1)
            throwTime = mSituation.mEstimates.mCoverTimes[base].mTime;
        if (throwTime < runTime) {
            time = throwTime;
            *byRun = 0;
            *toPath = 0;
        } else {
            time = runTime;
            *byRun = 1;
        }
    }
    return time;
}

// Works out what out can be made on each runner: at the base they are forced to first, then at the
// base they make for, then at the one after it.
void FieldingPredictor::EstimateOutChances(int)
{
    cBallActor* ball = mScene->mBall;
    cPlayer* holder = ball->mAttachedPlayer;
    if (!holder)
        mFielderAI->FindBallHolder(&holder, 0, -1);
    int holderSlot = holder->mInt460;
    ePlayerSlot slot;
    for (slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        RunnerForecast* runner = mSituation.mEstimates.GetRunner(slot);
        if (!runner->mPlayer)
            continue;
        RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(slot);
        if (runner->mForceBase != -1) {
            int byRun = 0;
            int toPath = 0;
            float ballTime = EstimateBallTime(runner->mForceBase, &byRun, &toPath);
            float runnerTime = -1.0f;
            int returning = runner->mAdvancing == 0;
            runnerTime = runner->mTime;
            int ignore = IsOutfieldSlot(holderSlot) && runner->mForceBase == BASE_FIRST &&
                         runner->mBase == BASE_FIRST && !returning;
            const float lateLimit = 0.3f;
            float margin = lateLimit;
            const float returnMargin = -0.2f;
            if (returning == 1 && mSituation.mEstimates.mRunnerCount > 1)
                margin = returnMargin;
            if (!ignore && ballTime < runnerTime + lateLimit) {
                chance->mBase = runner->mForceBase;
                chance->mKind = byRun ? OUT_BY_RUN : OUT_BY_THROW;
                chance->mInTime = ballTime < runnerTime;
                chance->mBallDistance =
                    FlatDistanceSquared(ball->mPosition, kBasePositions[runner->mForceBase]);
                chance->mForced = 1;
                chance->mPoint = gNoCoords;
                chance->mRunner = runner->mPlayer;
                chance->mMargin = runnerTime - ballTime;
                chance->mTime = chance->mInTime ? ballTime : -1.0f;
                if (byRun == 1)
                    chance->mPoint = kBasePositions[runner->mForceBase];
                if (returning == 1)
                    chance->mNotClose = ballTime > runnerTime + lateLimit;
            }
        }
        if (chance->mForced == 0) {
            int byRun = 0;
            int toPath = 0;
            float ballTime = EstimateBallTime(runner->mBase, &byRun, &toPath);
            int base = -1;
            float runnerTime = runner->mTime;
            int close = 0;
            int notClose = 0;
            int inTime = 0;
            int byRelay = 0;
            int unk24 = 0;
            const float lateLimit = 0.25f;
            float late = lateLimit;
            if (runner->mBase == BASE_HOME && mSituation.mAdditional.mSlot != -1)
                late *= 2.0f;
            if (ballTime < runnerTime + late) {
                base = runner->mBase;
                bool next = false;
                if (base == runner->mLastBase) {
                    const float holdTime = 2.0f;
                    float leaveTime = ballTime + holdTime;
                    if (leaveTime > runner->mNextTime) {
                        base = runner->mNextBase;
                        notClose = 1;
                        close = 0;
                        inTime = 0;
                        next = true;
                    }
                }
                if (!next) {
                    float margin = runnerTime - ballTime;
                    float limit = 1.0f;
                    if (base == BASE_HOME && runner->mOffBase == 1) {
                        if (byRun == 1)
                            limit += 3.0f;
                    } else if (runner->mOffBase == 0) {
                        limit = 0.5f;
                    }
                    if (margin < limit || runner->mAdvancing == 0) {
                        close = 1;
                        notClose = 0;
                        const float throwNeed = 0.35f;
                        const float runNeed = 0.0f;
                        float need = throwNeed;
                        if (byRun == 1)
                            need = runNeed;
                        inTime = margin > need;
                    } else {
                        close = 0;
                        notClose = 1;
                        inTime = 0;
                    }
                }
            } else {
                int nextBase = runner->mNextBase;
                if (nextBase != -1) {
                    base = nextBase;
                    inTime = 0;
                    ballTime = EstimateBallTime(base, &byRun, &toPath);
                    runnerTime = runner->mNextTime;
                    if (byRun == 1) {
                        float margin = runnerTime - ballTime;
                        const float low = -0.25f;
                        const float high = 1.0f;
                        if (margin > low && margin < high) {
                            close = 1;
                            notClose = 0;
                        } else {
                            close = 0;
                            notClose = 1;
                        }
                    } else {
                        BaseThrowTimes* times = &mSituation.mEstimates.mThrowTimes[base];
                        float directTime = times->mDirectTime;
                        float relayTime = times->mRelayTime;
                        float relayMargin = runnerTime - relayTime;
                        float directMargin = runnerTime - directTime;
                        int relaySooner = relayMargin > directMargin;
                        const float relayLimit = -0.5f;
                        const float directLimit = -0.2f;
                        float directLow = directLimit;
                        float relayLow = relayLimit;
                        if (mSituation.mAdditional.mSlot != -1 && base == BASE_HOME) {
                            directLow *= 3.0f;
                            relayLow *= 0.5f;
                        }
                        const float high = 0.75f;
                        if ((relayMargin > relayLow && relayMargin < high) ||
                            (directMargin > directLow && directMargin < high) ||
                            (nextBase == BASE_HOME && relayTime != 99.0f &&
                             relayMargin < 0.0f && directMargin > 0.0f)) {
                            close = 1;
                            if (relaySooner == 1)
                                byRelay = 1;
                        } else {
                            notClose = 1;
                            int relaySlot = -1;
                            if (mFielderAI->FindRelayMan(
                                    nextBase, holderSlot,
                                    holder->GetFieldingTuning()->GetRelayMinimumDistance(),
                                    &relaySlot, 0) == true)
                                byRelay = 1;
                        }
                        if (byRelay == 1)
                            ballTime = relayTime;
                        else
                            ballTime = directTime;
                    }
                }
            }
            chance->mBase = base;
            chance->mKind = byRun ? OUT_BY_RUN : OUT_BY_THROW;
            chance->mInTime = inTime;
            chance->mBallDistance = FlatDistanceSquared(ball->mPosition, kBasePositions[base]);
            chance->mForced = 0;
            chance->mClose = close;
            chance->mNotClose = notClose;
            chance->mByRelay = byRelay;
            chance->mUnk24 = unk24;
            chance->mPoint = gNoCoords;
            chance->mRunner = runner->mPlayer;
            chance->mMargin = runnerTime - ballTime;
            chance->mTime = -1.0f;
            if (byRun == 1) {
                if (toPath == 1)
                    chance->mPoint = mSituation.mEstimates.mRunTimes[base].mPathPoint;
                else
                    chance->mPoint = kBasePositions[base];
            }
        }
    }
    mSituation.mEstimates.mOutInTime = 0;
    mSituation.mEstimates.mForceChance = 0;
    for (slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(slot);
        if (chance->mInTime == 1)
            mSituation.mEstimates.mOutInTime = 1;
        if (chance->mForced == 1)
            mSituation.mEstimates.mForceChance = 1;
    }
}

// Chooses the play the fielders cover, by the way the live play started. Returns true when that
// play needs no more thought.
bool FieldingPredictor::ChoosePlay(cFielderCommandSet* commands)
{
    bool settled = false;
    switch (mSituation.mUnk4) {
    case 0:
        break;
    case 1:
        mPlay = ChooseHitPlay();
        break;
    case 3:
        settled = true;
        mPlay = ChooseMode3Action();
        break;
    case 2:
        settled = true;
        mPlay = ChooseMode2Action();
        break;
    case 4:
        settled = true;
        mPlay = ChooseMode4Action();
        break;
    }
    return settled;
}

// How deep a ball is hit.
enum eHitDepth {
    HIT_DEEP,
    HIT_SHALLOW,
    HIT_INFIELD,
    HIT_OVER_WALL
};

// Which part of the field a ball is hit to, looking out from home plate.
enum eHitField {
    FIELD_FOUL_LEFT,
    FIELD_LEFT_LINE,
    FIELD_LEFT,
    FIELD_CENTER,
    FIELD_RIGHT,
    FIELD_RIGHT_LINE,
    FIELD_FOUL_RIGHT
};

// Chooses the play the fielders cover after a hit, by where the ball goes and who is on base: by
// how deep it is hit and to which part of the field, seen from home plate. The part goes by the
// point where the ball comes down. A ball somebody can catch in the air is a fly, and its depth
// goes by where it first comes low enough to catch. The fielding minigame has a play of its own.
//
// To the shallow outfield the plays are those for singles and pop-flies, but a pop-fly to right
// with the lead runner on first or second gets that of a double. Past it they are those for doubles
// and long flies, and doubles have their own along the foul lines. A ball over the wall has
// one play to each side. One in the infield gets a sacrifice bunt play, by the lead runner's base,
// and a foul ball there that of a foul single. With the bases loaded a single to left gets the play
// for runners on second and third, because the test for those comes after the one for all three.
int FieldingPredictor::ChooseHitPlay()
{
    int play = PLAY_DEFAULT;
    int fly = 0;
    COORD3 point = gZeroCoord3;
    int occupied[NUM_BASES];
    if (mScene->mMode == 9)
        return PLAY_FIELDING_MINIGAME;
    if (mPredictions.mUnk0 == 1) {
        fly = 1;
        point = mPredictions.mHighCatchPoint;
    }
    int depth = GetHitDepth(fly, point);
    eHitField field;
    if (depth == HIT_DEEP || depth == HIT_OVER_WALL) {
        const COORD3 leftFoul = { 90.0f, 1.0f, -2.0f };
        const COORD3 leftLine = { 90.0f, 1.0f, 25.0f };
        const COORD3 middle = { 90.0f, 1.0f, 90.0f };
        const COORD3 rightLine = { 25.0f, 1.0f, 90.0f };
        const COORD3 rightFoul = { -2.0f, 1.0f, 90.0f };
        COORD3 ground = mPredictions.mGroundPoint;
        if (GetSide(leftFoul, ground) < 0.0f)
            field = FIELD_FOUL_LEFT;
        else if (GetSide(leftLine, ground) < 0.0f) {
            if (IsOutsideFoulLines(ground) == 1)
                field = FIELD_FOUL_LEFT;
            else
                field = FIELD_LEFT_LINE;
        } else if (GetSide(middle, ground) < 0.0f)
            field = FIELD_LEFT;
        else if (GetSide(rightLine, ground) < 0.0f)
            field = FIELD_RIGHT;
        else if (GetSide(rightFoul, ground) < 0.0f) {
            if (IsOutsideFoulLines(ground) == 1)
                field = FIELD_FOUL_RIGHT;
            else
                field = FIELD_RIGHT_LINE;
        } else
            field = FIELD_FOUL_RIGHT;
    } else {
        const COORD3 behindLeft = { 90.0f, 1.0f, -40.0f };
        const COORD3 left = { 112.0f, 1.0f, 67.0f };
        const COORD3 center = { 67.0f, 1.0f, 112.0f };
        const COORD3 right = { -40.0f, 1.0f, 90.0f };
        COORD3 ground = mPredictions.mGroundPoint;
        if (GetSide(behindLeft, ground) < 0.0f) {
            if (IsOutsideFoulLines(ground) == 1)
                field = FIELD_FOUL_LEFT;
            else
                field = FIELD_CENTER;
        } else if (GetSide(left, ground) < 0.0f) {
            if (IsOutsideFoulLines(ground) == 1)
                field = FIELD_FOUL_LEFT;
            else
                field = FIELD_LEFT;
        } else if (GetSide(center, ground) < 0.0f)
            field = FIELD_CENTER;
        else if (GetSide(right, ground) < 0.0f) {
            if (IsOutsideFoulLines(ground) == 1)
                field = FIELD_FOUL_RIGHT;
            else
                field = FIELD_RIGHT;
        } else if (IsOutsideFoulLines(ground) == 1)
            field = FIELD_FOUL_RIGHT;
        else
            field = FIELD_CENTER;
    }

    int bases = FindLeadingRunnerBase(occupied);
    if (depth == HIT_SHALLOW) {
        if (fly == 1) {
            switch (field) {
            case FIELD_LEFT:
                if (bases == 0)
                    play = PLAY_POP_LEFT_EMPTY;
                else if (occupied[BASE_THIRD] == 1)
                    play = PLAY_POP_LEFT_THIRD;
                else
                    play = PLAY_POP_LEFT;
                break;
            case FIELD_CENTER:
                if (bases == 3)
                    play = PLAY_POP_CENTER_THIRD;
                else
                    play = PLAY_POP_CENTER;
                break;
            case FIELD_RIGHT:
                if (bases == 0)
                    play = PLAY_POP_RIGHT_EMPTY;
                else if (bases == 3)
                    play = PLAY_POP_RIGHT_THIRD;
                else
                    play = PLAY_DOUBLE_RIGHT_RUNNERS;
                break;
            case FIELD_FOUL_LEFT:
                play = PLAY_FOUL_SINGLE_LEFT;
                break;
            case FIELD_FOUL_RIGHT:
                play = PLAY_FOUL_SINGLE_RIGHT;
                break;
            }
        } else {
            switch (bases) {
            case 0:
                switch (field) {
                case FIELD_LEFT:
                    play = PLAY_SINGLE_LEFT_EMPTY;
                    break;
                case FIELD_CENTER:
                    play = PLAY_SINGLE_CENTER_EMPTY;
                    break;
                case FIELD_RIGHT:
                    play = PLAY_SINGLE_RIGHT_EMPTY;
                    break;
                case FIELD_FOUL_LEFT:
                    play = PLAY_FOUL_SINGLE_LEFT;
                    break;
                case FIELD_FOUL_RIGHT:
                    play = PLAY_FOUL_SINGLE_RIGHT;
                    break;
                }
                break;
            case 1:
            case 3:
                switch (field) {
                case FIELD_LEFT:
                    if (occupied[BASE_FIRST] == 1 && occupied[BASE_SECOND] == 1
                        && occupied[BASE_THIRD] == 1)
                        play = PLAY_SINGLE_LEFT_SECOND_OR_LOADED;
                    if (occupied[BASE_SECOND] == 1 && occupied[BASE_THIRD] == 1)
                        play = PLAY_SINGLE_LEFT_SECOND_THIRD;
                    else
                        play = PLAY_SINGLE_LEFT_FIRST;
                    break;
                case FIELD_CENTER:
                    if (occupied[BASE_FIRST] == 1 && occupied[BASE_THIRD] == 1)
                        play = PLAY_SINGLE_CENTER_FIRST_THIRD;
                    else if (occupied[BASE_SECOND] == 1)
                        play = PLAY_SINGLE_CENTER_SECOND_OR_LOADED;
                    else if (occupied[BASE_FIRST] == 1)
                        play = PLAY_SINGLE_CENTER_FIRST;
                    else
                        play = PLAY_SINGLE_CENTER_EMPTY;
                    break;
                case FIELD_RIGHT:
                    if (occupied[BASE_FIRST] == 1 && occupied[BASE_SECOND] == 1
                        && occupied[BASE_THIRD] == 1)
                        play = PLAY_SINGLE_RIGHT_LOADED;
                    else if (occupied[BASE_SECOND] == 1)
                        play = PLAY_SINGLE_RIGHT_SECOND_OR_LOADED;
                    else if (occupied[BASE_FIRST] == 1 && occupied[BASE_THIRD] == 1)
                        play = PLAY_SINGLE_RIGHT_FIRST_THIRD;
                    else if (occupied[BASE_FIRST] == 1)
                        play = PLAY_SINGLE_RIGHT_FIRST;
                    else
                        play = PLAY_SINGLE_RIGHT_THIRD;
                    break;
                case FIELD_FOUL_LEFT:
                    play = PLAY_FOUL_SINGLE_LEFT;
                    break;
                case FIELD_FOUL_RIGHT:
                    play = PLAY_FOUL_SINGLE_RIGHT;
                    break;
                }
                break;
            case 2:
                switch (field) {
                case FIELD_LEFT:
                    play = PLAY_SINGLE_LEFT_SECOND_OR_LOADED;
                    break;
                case FIELD_CENTER:
                    play = PLAY_SINGLE_CENTER_SECOND_OR_LOADED;
                    break;
                case FIELD_RIGHT:
                    play = PLAY_SINGLE_RIGHT_SECOND_OR_LOADED;
                    break;
                case FIELD_FOUL_LEFT:
                    play = PLAY_FOUL_SINGLE_LEFT;
                    break;
                case FIELD_FOUL_RIGHT:
                    play = PLAY_FOUL_SINGLE_RIGHT;
                    break;
                }
                break;
            }
        }
    } else if (depth == HIT_DEEP) {
        if (fly == 1 && field != FIELD_FOUL_LEFT && field != FIELD_FOUL_RIGHT) {
            switch (field) {
            case FIELD_LEFT_LINE:
            case FIELD_LEFT:
                if (occupied[BASE_SECOND] == 1 && occupied[BASE_THIRD] == 1)
                    play = PLAY_FLY_LEFT_SECOND_THIRD;
                else if (bases == 3)
                    play = PLAY_FLY_LEFT_THIRD;
                else if (bases == 2)
                    play = PLAY_FLY_LEFT_SECOND;
                else if (bases == 1)
                    play = PLAY_FLY_LEFT_FIRST;
                else
                    play = PLAY_FLY_LEFT_EMPTY;
                break;
            case FIELD_RIGHT:
            case FIELD_RIGHT_LINE:
                if (occupied[BASE_SECOND] == 1 && occupied[BASE_THIRD] == 1)
                    play = PLAY_FLY_RIGHT_SECOND_THIRD;
                else if (occupied[BASE_FIRST] == 1 && occupied[BASE_THIRD] == 1)
                    play = PLAY_FLY_RIGHT_FIRST_THIRD;
                else if (bases == 3)
                    play = PLAY_FLY_RIGHT_THIRD;
                else if (bases == 2)
                    play = PLAY_FLY_RIGHT_SECOND;
                else if (bases == 1)
                    play = PLAY_FLY_RIGHT_FIRST;
                else
                    play = PLAY_FLY_RIGHT_EMPTY;
                break;
            }
        } else if (bases == 0) {
            switch (field) {
            case FIELD_LEFT_LINE:
                play = PLAY_DOUBLE_LEFT_LINE_EMPTY;
                break;
            case FIELD_LEFT:
                play = PLAY_DOUBLE_LEFT_EMPTY;
                break;
            case FIELD_RIGHT:
                play = PLAY_DOUBLE_RIGHT_EMPTY;
                break;
            case FIELD_RIGHT_LINE:
                play = PLAY_DOUBLE_RIGHT_LINE_EMPTY;
                break;
            case FIELD_FOUL_LEFT:
                play = PLAY_FOUL_DOUBLE_LEFT;
                break;
            case FIELD_FOUL_RIGHT:
                play = PLAY_FOUL_DOUBLE_RIGHT;
                break;
            }
        } else {
            switch (field) {
            case FIELD_FOUL_LEFT:
                play = PLAY_FOUL_DOUBLE_LEFT;
                break;
            case FIELD_LEFT_LINE:
                play = PLAY_DOUBLE_LEFT_LINE_RUNNERS;
                break;
            case FIELD_LEFT:
                if (occupied[BASE_FIRST] == 1 && occupied[BASE_SECOND] == 0
                    && occupied[BASE_THIRD] == 0)
                    play = PLAY_DOUBLE_LEFT_FIRST;
                else if (occupied[BASE_FIRST] == 0 && occupied[BASE_SECOND] == 1
                         && occupied[BASE_THIRD] == 0)
                    play = PLAY_DOUBLE_LEFT_SECOND;
                else if (occupied[BASE_FIRST] == 0 && occupied[BASE_SECOND] == 1
                         && occupied[BASE_THIRD] == 1)
                    play = PLAY_DOUBLE_LEFT_SECOND_THIRD;
                else if (occupied[BASE_FIRST] == 0 && occupied[BASE_SECOND] == 0
                         && occupied[BASE_THIRD] == 1)
                    play = PLAY_DOUBLE_LEFT_THIRD;
                else
                    play = PLAY_DOUBLE_LEFT_RUNNERS;
                break;
            case FIELD_RIGHT:
                if (fly == 1 && bases == 3)
                    play = PLAY_POP_RIGHT_THIRD;
                else
                    play = PLAY_DOUBLE_RIGHT_RUNNERS;
                break;
            case FIELD_RIGHT_LINE:
                play = PLAY_DOUBLE_RIGHT_LINE_RUNNERS;
                break;
            case FIELD_FOUL_RIGHT:
                play = PLAY_FOUL_DOUBLE_RIGHT;
                break;
            }
        }
    } else if (depth == HIT_OVER_WALL) {
        switch (field) {
        case FIELD_FOUL_LEFT:
        case FIELD_LEFT_LINE:
        case FIELD_LEFT:
            play = PLAY_OVER_WALL_LEFT;
            break;
        case FIELD_CENTER:
        case FIELD_RIGHT:
        case FIELD_RIGHT_LINE:
        case FIELD_FOUL_RIGHT:
            play = PLAY_OVER_WALL_RIGHT;
            break;
        }
    } else {
        switch (bases) {
        case 0:
        case 1:
            play = PLAY_BUNT_FIRST;
            break;
        case 2:
            play = PLAY_BUNT_SECOND_TO_FIRST;
            break;
        case 3:
            play = PLAY_BUNT_THIRD;
            break;
        default:
            play = PLAY_BUNT_FIRST;
            break;
        }
        if (field == FIELD_FOUL_RIGHT)
            play = PLAY_FOUL_SINGLE_RIGHT;
        else if (field == FIELD_FOUL_LEFT)
            play = PLAY_FOUL_SINGLE_LEFT;
    }
    return play;
}

// Picks the cover for a pitch nobody hit: a steal, the batter running on a dropped third strike,
// or a loose ball.
int FieldingPredictor::ChooseMode2Action()
{
    int play = PLAY_STANDARD_PITCH;
    if (mScene->mUnk700->mRunnerAI->HasStealStarted() == 1) {
        int base = FindStealBase();
        if (base == -1)
            base = BASE_HOME;
        const int plays[NUM_BASES] = { PLAY_STANDARD_PITCH, PLAY_STEAL_SECOND_CATCHER,
                                       PLAY_STEAL_THIRD_CATCHER, PLAY_STEAL_HOME_CATCHER };
        play = plays[base];
        cStealPlayStartedEvent event;
        event.SetBase(base);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    } else if (mScene->mUnk700->GetBatterRunning() == 1) {
        play = PLAY_DROPPED_THIRD_STRIKE_LOOSE;
        if (mScene->mBall->mAttachedPlayer == mScene->mPlayers[INFIELD_CATCHER])
            play = PLAY_WILD_DROPPED_THIRD_STRIKE;
    } else if (mScene->mUnk700->mCatchCode != PITCH_CATCH_NONE) {
        play = PLAY_WILD_DROPPED_THIRD_STRIKE;
    }
    return play;
}

// Mode 4 always queues the same action code.
int FieldingPredictor::ChooseMode4Action()
{
    return PLAY_WILD_PITCH;
}

// Mode 3 selects an action by base, using the second base when none was recorded.
int FieldingPredictor::ChooseMode3Action()
{
    int base = mPredictions.mAction.mBase;
    if (base == -1)
        base = 1;

    int play;
    if (mPredictions.mAction.mStealing == 1) {
        const int plays[NUM_BASES] = { PLAY_STANDARD_PITCH, PLAY_STEAL_SECOND_PITCHER,
                                       PLAY_STEAL_THIRD_PITCHER, PLAY_STEAL_HOME_PITCHER };
        play = plays[base];
    } else {
        const int plays[NUM_BASES] = { PLAY_PICKOFF_FIRST, PLAY_PICKOFF_SECOND,
                                       PLAY_PICKOFF_THIRD, PLAY_STANDARD_PITCH };
        play = plays[base];
    }
    return play;
}

// How deep a batted ball is hit, an eHitDepth: in the infield, to the shallow outfield or deep.
// With given set it goes by the point, and the limits are 60 and 210 feet from home. Otherwise it
// goes by the spot worked out for the ball, and they are 90 and 230 feet. A deep ball also counts
// as shallow when the fielder who gets it has it within 4.3 seconds, or when the point is given and
// nobody is found to get it. A ball without given set that is still deep, goes over the wall and
// comes with a point of all zeros counts as over the wall.
int FieldingPredictor::GetHitDepth(int given, COORD3 point)
{
    cPlayerFieldingTuning* tuning = GetDefender(INFIELD_PITCHER)->GetFieldingTuning();
    int depth;
    if (given == 1) {
        float distance = GroundLengthSquared(point);
        if (distance < FEET_SQUARED(tuning->GetGivenInfieldFeet()))
            depth = HIT_INFIELD;
        else if (distance < FEET_SQUARED(tuning->GetGivenShallowFeet()))
            depth = HIT_SHALLOW;
        else
            depth = HIT_DEEP;
        if (!depth) {
            int slot = mPredictions.mUnk4B4[0].mSlot;
            float time = -1.0f;
            if (slot != -1) {
                time = mPredictions.mPositions[slot].mUnk18;
            } else {
                for (int i = 0; i < 9; i++) {
                    slot = mPredictions.mUnk448[i].mSlot;
                    if (mPredictions.mPositions[slot].mUnk4C == 1) {
                        time = mPredictions.mPositions[slot].mUnk44;
                        break;
                    }
                }
            }
            if (time < tuning->GetGivenShallowTime())
                depth = HIT_SHALLOW;
        }
    } else {
        float distance = GroundLengthSquared(mPredictions.mStopPoint);
        if (distance < FEET_SQUARED(tuning->GetInfieldFeet()))
            depth = HIT_INFIELD;
        else if (distance < FEET_SQUARED(tuning->GetShallowFeet()))
            depth = HIT_SHALLOW;
        else
            depth = HIT_DEEP;
        if (!depth) {
            float time = mPredictions.mPositions[mPredictions.mUnk448[0].mSlot].mUnk44;
            time -= mScene->GetFrameTime();
            if (time < tuning->GetShallowTime())
                depth = HIT_SHALLOW;
            if (!depth && mScene->mBall->GetOverWallTime() != -1.0f && Same(point, gZeroCoord3))
                depth = HIT_OVER_WALL;
        }
    }
    return depth;
}

// The base a runner is stealing, looking from home back. With a runner already on that base, or on
// first when nobody is stealing, it gives home.
int FieldingPredictor::FindStealBase()
{
    int result = -1;
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    FieldBase base;
    for (base = BASE_HOME; base > BASE_FIRST; --base) {
        if (runners->GetRunnerStealingTo(base)) {
            result = base;
            break;
        }
    }
    if (base <= BASE_THIRD) {
        if (mScene->GetBaseRunner(base))
            result = BASE_HOME;
    }
    return result;
}

// Counts the bases up to the lead runner's, 0 with nobody on, and marks each base that has a
// runner.
int FieldingPredictor::FindLeadingRunnerBase(int* occupied)
{
    if (occupied) {
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base)
            occupied[base] = 0;
    }
    int result = 0;
    cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
    if (runner) {
        result = 1;
        if (occupied)
            occupied[BASE_FIRST] = 1;
    }
    runner = mScene->mPlayers[kSlotRunnerSecond];
    if (runner) {
        result = 2;
        if (occupied)
            occupied[BASE_SECOND] = 1;
    }
    runner = mScene->mPlayers[kSlotRunnerThird];
    if (runner) {
        result = 3;
        if (occupied)
            occupied[BASE_THIRD] = 1;
    }
    return result;
}

// How long a throw from one base to another takes the fielder who covers the first: getting it away
// and its flight. With nobody there it is 1.8 seconds for more than 95 feet and 1.4 for less.
float FieldingPredictor::EstimateNextThrowTime(int from, int to)
{
    int slot = mSituation.mBaseAssignments90.GetSlot(from);
    float time = -1.0f;
    if (slot == -1) {
        float distance = FlatLengthSquared(Subtract(kBasePositions[from], kBasePositions[to]));
        if (distance > 1140.0f * 1140.0f)
            time = 1.8f;
        else
            time = 1.4f;
    } else {
        cBallActor* ball = GetBall();
        cPlayer* thrower = GetDefender(slot);
        COORD3 target = kBasePositions[to];
        COORD3 start = kBasePositions[from];
        target.y += thrower->GetFieldingTuning()->GetThrowTargetHeight();
        const float speed = 65.0f;
        float throwSpeed = thrower->GetHardestThrowSpeed(Length(Subtract(start, target)), speed);
        float flight = ball->GetThrowTime(thrower, start, target, throwSpeed);
        time = mFielderAI->GetThrowTime(ball, thrower, target, start, 0);
        time += flight;
    }
    return time;
}

// The three outfield positions occupy slots 6 through 8.
int FielderSlotRules::IsOutfieldSlot(int slot)
{
    return (unsigned int)slot - NUM_INFIELDERS < NUM_OUTFIELDERS;
}

// Includes every slot outside the three outfield positions.
bool FielderSlotRules::IsOutsideOutfield(int slot)
{
    return !IsOutfieldSlot(slot);
}

// Matches a base to its infield coverage slots. The shortstop also covers second.
bool FielderSlotRules::IsInfieldCoverageSlot(int base, int slot)
{
    bool covers = false;
    switch (base) {
    case 0:
        if (slot == INFIELD_FIRSTBASE)
            covers = true;
        break;
    case 1:
        if (slot == INFIELD_SECONDBASE || slot == INFIELD_SHORTSTOP)
            covers = true;
        break;
    case 2:
        if (slot == INFIELD_THIRDBASE)
            covers = true;
        break;
    case 3:
        if (slot == INFIELD_CATCHER)
            covers = true;
        break;
    }
    return covers;
}

// Moves a point that is over 95 feet from the mound to 83 feet from it. Returns whether it did.
bool FielderSlotRules::KeepNearMound(COORD3* point)
{
    COORD3 way = Subtract(*point, kMoundPosition);
    if (GroundLengthSquared(way) > 1140.0f * 1140.0f) {
        *point = Add(kMoundPosition, Scale(Normalize(way), 996.0f));
        return true;
    }
    return false;
}

// Whether a point is on the infield, within 95 feet of the pitcher's rubber.
bool FielderSlotRules::IsInInfield(const COORD3& point)
{
    return GroundLengthSquared(Subtract(point, kMoundPosition)) < 1140.0f * 1140.0f;
}

// The point nearest a player on the straight way from one point to another, all on the ground.
COORD3 FielderSlotRules::FindNearestPointOnPath(cPlayer* player, COORD3 from, COORD3 to)
{
    from.y = 0.0f;
    to.y = 0.0f;
    COORD3 way = Subtract(to, from);
    COORD3 position = Flatten(player->GetPosition());
    COORD3 nearest;
    float length = GroundLengthSquared(way);
    if (length < 0.0001f) {
        nearest = from;
    } else {
        float share = DotProduct(Subtract(position, from), way);
        share /= length;
        if (share < 0.0f)
            nearest = from;
        else if (share > 1.0f)
            nearest = to;
        else
            nearest = Add(from, Scale(way, share));
    }
    return nearest;
}

// Finds the stretches of time in which the ball is less than ten feet up, from now until it stops
// or goes over a wall. Where it hits something in the ballpark they end for good, or else the
// stretch is split there.
void FielderSlotRules::FindCatchWindows(cBallActor* ball, cTPScene* scene, CatchWindows* windows)
{
    float now = ball->mFlightTime;
    const float step = 0.000001f;
    int count = 0;
    bool low = false;
    float length = ball->GetRemainingTime();
    float stopTime = ball->FindNextEventTime(FLIGHT_STOPPED, now);
    if (stopTime > now && length + now > stopTime)
        length = stopTime - now;
    float overTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, now);
    if (overTime > now && length + now > overTime)
        length = overTime - now;
    float start = 0.0f;
    float end = length;
    if (windows->mBeforeBallpark) {
        float hitTime = ball->FindNextEventTime(FLIGHT_BALLPARK, now);
        if (hitTime > now)
            end = hitTime - now;
    }
    float time = start;
    while (time < end) {
        if (time == start)
            low = ball->GetPositionAfter(start).y < 120.0f;
        if (low) {
            windows->mStart[count] = time;
            float riseTime = ball->FindNextEventTime(FLIGHT_ABOVE_TEN_FEET, time + step + now);
            if (!windows->mBeforeBallpark) {
                float limit = end;
                if (riseTime > time + step + now)
                    limit = riseTime;
                float hitTime = ball->FindNextEventTime(FLIGHT_BALLPARK, time + step + now);
                if (hitTime > time + now && hitTime < limit) {
                    time = windows->mEnd[count++] = hitTime - now;
                    if (count >= CatchWindows::MAX_WINDOWS)
                        break;
                    windows->mStart[count] = time;
                }
            }
            if (riseTime > time + step + now && time < end) {
                time = windows->mEnd[count++] = riseTime - now;
                if (count >= CatchWindows::MAX_WINDOWS)
                    break;
                low = false;
            } else {
                time = windows->mEnd[count++] = end;
                break;
            }
        } else {
            float fallTime = ball->FindNextEventTime(FLIGHT_BELOW_TEN_FEET, time + step + now);
            if (fallTime > time + step + now && time < end) {
                time = fallTime - now;
                low = true;
            } else {
                break;
            }
        }
    }
    windows->mCount = count;
}

float gSlowBallSpeedSquared = 180.0f * 180.0f; // inches a second, squared: 15 feet a second
float gSlowBallTime = 1.0f;                    // how many seconds from now its speed is tested
int gSlowBallTries = 15;                       // one more than the points tried
float gSlowBallReach = 2.5f;                   // feet the ball may roll while they come
float gSlowBallStep = 0.1f;                    // seconds between the points tried

// Finds the first place where a fielder can meet the ball while it is low enough to catch. For a
// ball that will be slow in a second they go straight for it, when it moves less than 2.5 feet
// while they do. Otherwise each stretch of time is searched, from the time when the ball is
// nearest to the fielder: when that leaves time to spare the search halves what is left of the
// stretch, and when it does not it moves by a third of the time that is missing. A fielder who is
// late by less than 15% of the wait beyond half a second still makes it. When no place is found
// the meeting is where the ball's path ends, or where the last stretch ends when there are at
// least two and they end for good at the ballpark.
void FielderSlotRules::FindEarliestMeeting(cBallActor* ball, cPlayer* fielder,
                                           const CatchWindows* windows, BallMeetingPoint* meeting)
{
    meeting->mFound = 0;
    COORD3 slow = ball->GetVelocityAfter(gSlowBallTime);
    if (DotProduct(slow, slow) < gSlowBallSpeedSquared) {
        float wait = 0.0f;
        COORD3 point = gZeroCoord3;
        for (int i = 1; i < gSlowBallTries; ++i) {
            COORD3 start = ball->GetPositionAfter(wait);
            float time = windows->mDelay + fielder->GetFieldingTime(start, &start, 3, 10, 21, 0);
            COORD3 end = ball->GetPositionAfter(time);
            point = end;
            if (point.y <= 144.0f) {
                float distance = LengthSquared(Subtract(point, start));
                if (distance < FEET_SQUARED(gSlowBallReach)) {
                    meeting->mTime = time;
                    meeting->mPoint = point;
                    meeting->mFound = 1;
                    return;
                }
            }
            wait += gSlowBallStep;
        }
    }
    float shortest = 0.05f;
    float share = 1.0f - 0.85f;
    float longWait = 0.5f;
    float close = 3.0f * (1.0f / 60.0f);
    float nudge = 0.01f;
    COORD3 here = Flatten(fielder->GetPosition());
    float nearest = -1.0f;
    float best = -1.0f;
    COORD3 point = gZeroCoord3;
    COORD3 facing = gZeroCoord3;
    int i = 0;
    int attempts = 20;
    meeting->mFound = 0;
    for (; i < windows->mCount; ++i) {
        float start = windows->mStart[i];
        float end = windows->mEnd[i];
        float fielderTime = -1.0f;
        float time = -1.0f;
        float margin = -1.0f;
        bool early = false;
        for (int attempt = 1; attempt < attempts; ++attempt) {
            if (attempt == 1) {
                nearest = ball->FindNearestTime(here, windows->mStart[i], windows->mEnd[i], 0, 0);
                time = nearest;
                if (time > windows->mStart[i]) {
                    time += nudge;
                    time = CLAMP(time, windows->mStart[i], windows->mEnd[i]);
                }
            }
            point = ball->GetPositionAfter(time);
            facing = Scale(ball->GetVelocityAfter(time), -1.0f);
            float heading = 0.0f;
            const float slowest = 264.0f;
            const float* way = 0;
            if (DotProduct(facing, facing) > slowest * slowest) {
                heading = GetHeading(facing);
                way = &heading;
            }
            fielderTime = windows->mDelay
                + fielder->GetFieldingTime(point, &point, windows->mMode, 10, 21, way);
            margin = time - fielderTime;
            if (attempt == 1) {
                meeting->mMargin = margin;
                early = margin > 0.0f;
            }
            if (margin > 0.0f) {
                meeting->mFound = 1;
                best = time;
            }
            if (margin < 0.0f && time > longWait && -margin / (time - longWait) < share) {
                meeting->mFound = 1;
                best = time;
                break;
            }
            if (Abs(margin) < close) {
                meeting->mFound = 1;
                best = time;
                break;
            }
            if (early) {
                if (end - start < shortest)
                    break;
                if (margin > 0.0f)
                    end = time;
                else
                    start = time;
                time = (start + end) * 0.5f;
            } else {
                if (time == end)
                    break;
                time -= margin * 0.33f;
                time = CLAMP(time, start, end);
            }
        }
        if (meeting->mFound) {
            if (best < 0.0f)
                best = ball->GetRemainingTime();
            meeting->mTime = best;
            meeting->mPoint = ball->GetPositionAfter(best);
            return;
        }
    }
    float last = -1.0f;
    if (windows->mBeforeBallpark && windows->mCount > 1)
        last = windows->mEnd[windows->mCount - 1];
    else
        last = ball->GetRemainingTime();
    last -= 0.001f;
    COORD3 lastPoint = ball->GetPositionAfter(last);
    meeting->mPoint = lastPoint;
    float time = windows->mDelay
        + fielder->GetFieldingTime(meeting->mPoint, &meeting->mPoint, windows->mMode, 10, 21, 0);
    COORD3 there = ball->GetPositionAfter(time);
    if (FlatDistanceSquared(there, lastPoint) < 576.0f)
        meeting->mTime = time;
    else
        meeting->mTime = MAX(last, time);
}

// Whether something that moves in a direction from one point is headed for another: within 75
// degrees of it along the ground. distance and cosine, where given, get how far apart the points
// are and the cosine of the angle.
bool FielderSlotRules::IsHeadedFor(COORD3 from, COORD3 direction, COORD3 to, float* distance,
                                   float* cosine)
{
    COORD3 way = Subtract(to, from);
    way.y = 0.0f;
    if (distance)
        *distance = Length(way);
    way = Normalize(way);
    float along = DotProduct(direction, way);
    if (cosine)
        *cosine = along;
    const float limit = 0.258819f;
    return along > limit;
}

// Frees the array.
void LivePlayEnum::Clear()
{
    if (mPlays) {
        delete[] mPlays;
        mPlays = 0;
        mCount = 0;
    }
}

// Estimates the fielder's arrival time when moving toward and facing the same point.
float cLivePlayAI::EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode)
{
    return player->GetFieldingTime(*point, point, mode, 9, 0, 0);
}

// Plays out a fielder's throw to a point and returns when the ball leaves their hand.
float cLivePlayAI::EstimateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                        const COORD3& target, int hurry, int kind,
                                        COORD3* point, float* throwSpeed)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return PredictThrowRelease(ball, player, target, animation, point, throwSpeed);
}

// Plays out one throwing animation and returns when the ball leaves the fielder's hand, with the
// point it leaves from.
float cLivePlayAI::PredictThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                                       int animation, COORD3* point, float* throwSpeed)
{
    if (animation == ANIM_THROW_UNKNOWN) {
        ReportDebugMessage("BUG_HUNT! throw_style = ANIM_THROW_UNKNOWN\n");
        *(int*)5 = 6;
    }
    if (animation == ANIM_THROW_NONE) {
        ReportDebugMessage("BUG_HUNT! throw_style = ANIM_THROW_NONE\n");
        *(int*)7 = 8;
    }
    float result = 0.0f;
    cPlayerAction* action = player->TakePooledActions(1);
    cThrowGoal* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetAllowance(10);
    float time = 0.0f;
    int found = action->PredictEvent(&time, point, 0, 0);
    if (throwSpeed)
        *throwSpeed = goal->GetThrowSpeed();
    if (found == 1) {
        if (point && point->y == -1000.0f)
            *point = ball->mPosition;
    } else {
        OnThrowTimeUnknown();
    }
    ReturnOwnedActionChain(action);
    result = time;
    return result;
}

// The quicker estimate of when a fielder's throw to a point leaves their hand.
float cLivePlayAI::ApproximateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                           const COORD3& target, int hurry, int kind,
                                           COORD3* point, float* throwSpeed, const COORD3*)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return TabulateThrowRelease(ball, player, target, animation, point, throwSpeed, 0);
}

// Looks up how long a throwing animation holds the ball, and adds time for a fielder who has to
// turn around first.
float cLivePlayAI::TabulateThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                                        int animation, COORD3* point, float* throwSpeed,
                                        const COORD3* offset)
{
    cPlayerAction* action = player->TakePooledActions(1);
    cThrowGoal* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetAllowance(10);
    if (throwSpeed)
        *throwSpeed = goal->GetThrowSpeed();
    ReturnOwnedActionChain(action);

    float heading = player->mNodes618[0]->GetHeading();
    COORD3 facing = Normalize(HeadingDirection(heading));
    const float reach = 18.0f;
    *point = Add(player->GetPosition(), Scale(facing, reach));
    if (offset)
        AddTo(*point, *offset);
    float turnTime = 0.0f;
    if (animation <= 11) {
        float direction = atan2f(target.x - player->GetPosition().x,
                                 target.z - player->GetPosition().z);
        float turn = Abs(AngleBetween(heading, direction));
        if (turn > 1.5707965f) {
            if (player->IsInfieldSlot())
                turnTime = 0.4f;
            else
                turnTime = 1.0f;
        }
    }
    const float times[31] = {
        0.5f, 0.8f, 0.9f, 0.5f, 0.7f, 0.5f, 0.6f, 0.33f, 0.5f, 0.25f, 0.25f,
        0.33f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
        0.67f, 0.67f, 0.33f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };
    float time = times[animation] + turnTime;
    return time;
}

// How long the ball takes to reach a point from the fielder's hand, by playing out the throw.
float cLivePlayAI::PredictBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                           const COORD3& target, int hurry, int kind)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return PredictBallTransferTime(ball, player, target, animation);
}

// The same time for one throwing animation.
float cLivePlayAI::PredictBallTransferTime(cBallActor* ball, cPlayer* player,
                                           const COORD3& target, int animation)
{
    COORD3 point = gNoCoords;
    float throwSpeed = 0.0f;
    float release = PredictThrowRelease(ball, player, target, animation, &point, &throwSpeed);
    float speed = player->GetHardestThrowSpeed(Length(Subtract(point, target)), throwSpeed);
    float flight = ball->GetThrowTime(player, point, target, speed);
    return release + flight;
}

// The quicker estimate of how long the ball takes to reach a point from the fielder's hand.
float cLivePlayAI::EstimateBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                            const COORD3& target, int hurry, int kind,
                                            const COORD3* offset)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return EstimateBallTransferTime(ball, player, target, animation, offset);
}

// The same estimate for one throwing animation.
float cLivePlayAI::EstimateBallTransferTime(cBallActor* ball, cPlayer* player,
                                            const COORD3& target, int animation,
                                            const COORD3* offset)
{
    COORD3 point = gNoCoords;
    float throwSpeed = 0.0f;
    float release =
        TabulateThrowRelease(ball, player, target, animation, &point, &throwSpeed, offset);
    float distance = Length(Subtract(point, target));
    float speed = player->GetHardestThrowSpeed(distance, throwSpeed);
    float flight = ball->GetThrowTime(player, point, target, speed);
    return release + flight;
}

// Allows a second for a toss to a base, let go a foot in front of the fielder.
float cLivePlayAI::GetBaseTossTime(cPlayer* player, int base, COORD3* point, float* throwSpeed)
{
    float time = 0.0f;
    const float release = 0.55f;
    const float flight = 0.45f;
    time = release + flight;
    COORD3 position = Flatten(player->GetPosition());
    COORD3 direction = Normalize(Subtract(kBasePositions[base], position));
    const float reach = 12.0f;
    *point = Add(position, Scale(direction, reach));
    cPlayerAction* action = player->TakePooledActions(1);
    cThrowGoal* goal = action->StartThrow();
    goal->SelectAnimation(8);
    *throwSpeed = goal->GetThrowSpeed();
    ReturnOwnedActionChain(action);
    return time;
}

// Plays out the pitcher's pickoff throw to a base and returns when the ball leaves their hand.
float cLivePlayAI::PredictPickoffTime(int base)
{
    float time = 0.0f;
    COORD3 target = mFielderAI->GetInsideBaseCoords(base);
    int animation = 17;
    switch (base) {
    case BASE_FIRST:
        animation = 17;
        break;
    case BASE_SECOND:
        animation = 19;
        break;
    case BASE_THIRD:
        animation = 18;
        break;
    default:
        animation = 17;
        break;
    }
    cPlayer* pitcher = mDefenders[INFIELD_PITCHER];
    int setup = 2;
    if (pitcher->mSlot == INFIELD_PITCHER) {
        cPlayerAction* action = pitcher->TakePooledActions(1);
        action->StartThrow()->SetDestination(target)->SelectAnimation(animation);
        action->SetPace(setup);
        action->SetStartPace(setup);
        action->SetAllowance(10);
        if (!action->PredictEvent(&time, 0, 0, 0))
            OnThrowTimeUnknown();
        ReturnOwnedActionChain(action);
    }
    return time;
}

// How long a fielder takes to throw a given distance, and how hard they throw it.
float cLivePlayAI::GetThrowTime(cBallActor* ball, cPlayer* player, const COORD3& from,
                                const COORD3& to, float* throwSpeed)
{
    float distance = FlatLengthSquared(Subtract(from, to));
    float speed = 0.0f;
    float time;
    if (distance < 1620.0f * 1620.0f) {
        time = 0.69f;
        speed = 50.0f;
    } else if (distance < 3000.0f * 3000.0f) {
        time = 0.88f;
        speed = 65.0f;
    } else {
        time = 1.1f;
        speed = 75.0f;
    }
    if (throwSpeed)
        *throwSpeed = speed;
    return time;
}

// How good a fielder's throw can be expected to be, from 0 to 1: 0.3 of it for how easy the throw
// is, half for the fielder's accuracy, and 0.2 for the distance, which counts for less the nearer
// it is to 400 feet, or to 150 feet for the throws other than 2 to 5. Up to 0.3 more or less by a
// difficulty setting for how well the user's or the computer's players throw.
float cLivePlayAI::RateThrow(cPlayer* fielder, COORD3 target, int animation)
{
    cPlayerAction* action = fielder->TakePooledActions(1);
    cThrowGoal* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    goal->SetPace(kPaceSprint);
    goal->SetStartPace(kPaceSprint);
    goal->SetAllowance(9);
    int difficulty = goal->GetThrowDifficulty(fielder);
    ReturnOwnedActionChain(action);
    float ease = 0.0f;
    switch (difficulty) {
    case 0:
        ease = 1.0f;
        break;
    case 1:
        ease = 0.9f;
        break;
    case 2:
        ease = 0.7f;
        break;
    case 3:
        ease = 0.5f;
        break;
    case 4:
        ease = 0.2f;
        break;
    }
    float distance = FlatDistanceSquared(fielder->mPosition, target);
    float closeness = 0.0f;
    switch (animation) {
    case 2:
    case 3:
    case 4:
    case 5:
        closeness = 1.0f - distance / FEET_SQUARED(400.0f);
        break;
    default:
        closeness = 1.0f - distance / FEET_SQUARED(150.0f);
        break;
    }
    float accuracy = fielder->mThrowAccuracy;
    const float accuracyShare = 0.5f;
    const float easeShare = 0.3f;
    const float closenessShare = 0.2f;
    float rating = accuracy * accuracyShare + ease * easeShare + closeness * closenessShare;
    int selector = TUNING_USER_THROW_ACCURACY;
    if (fielder->HasNoController() == 1)
        selector = TUNING_CPU_THROW_ACCURACY;
    float tuning = fielder->GetTuningBlend(selector);
    tuning = Interpolate(-0.3f, tuning, 0.3f);
    rating += tuning;
    rating = CLAMP(rating, 0.0f, 1.0f);
    return rating;
}

// Chooses the side of a base for a throw, and where its receiver stands, to keep clear of a
// runner. On a steal it is close when the ball beats the runner there or is less than 0.35 seconds
// behind, for a runner who did not start from a base past it. A receiver who has to slow down to
// turn to the base stands behind it.
ThrowSide cLivePlayAI::PlanThrowSide(cPlayer* thrower, cPlayer* player, cBallActor* ball,
                                     const COORD3& from, int base, const COORD3& position,
                                     int steal, int dodge)
{
    ThrowSide side;
    bool close = false;
    COORD3 basePoint = GetBasePosition(base);
    basePoint.y += player->GetFieldingTuning()->GetThrowTargetHeight();
    RunnerInWay runner = FindRunnerInWay(base, from, basePoint);
    if ((steal == 1 || steal == 2) && runner.mRunner
        && base >= runner.mRunner->GetOwnBase()) {
        const float margin = 0.35f;
        float runnerTime =
            mScene->mUnk700->mRunnerAI->EstimateRunnerTime(runner.mRunner->mSlot, base);
        float ballTime = EstimateBallTransferTime(ball, thrower, base, basePoint, 1, 0, 0);
        close = ballTime < runnerTime + margin;
    }
    if (runner.mRunner)
        side = ChooseThrowSide(thrower, player, base, from, basePoint, position, runner, close,
                               dodge);
    if (dodge == 1 && player->MustSlowDownFor(basePoint) == 1)
        side.SetStand(THROW_STAND_BEHIND);
    return side;
}

float gRunnerInWayDistanceSquared = 18.0f * 18.0f;      // inches from the throw's line, squared
float gRunnerForBaseDistanceSquared = 48.0f * 48.0f;    // farther out, one for the base goes first
float gRunnerNearThrowDistanceSquared = 180.0f * 180.0f; // farther out, a runner may not count
float gRunnerInWayTurn = 3.0f;                          // degrees, for a runner on the line
float gRunnerSideTurn = 30.0f;                          // degrees, for one to a side of it
float gUnusedRunnerSideNumber = 100.0f;                 // nothing reads this one

// Finds the runner who is most in the way of a throw to a base. A runner counts within 15 feet of
// the throw's line, bound for the base, or live and bound for the one before it. The one nearest
// to the line is taken. A runner bound for the base also replaces another one who is more than 4
// feet from the line, and only gives way to one who is bound for it too.
RunnerInWay cLivePlayAI::FindRunnerInWay(int base, const COORD3& from, const COORD3& basePoint)
{
    RunnerInWay best;
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* runner = runners->GetLeadingRunnerBySlot();
    float throwAngle = HeadingTo(basePoint, from) * 57.295773f;
    for (; runner; runner = runners->GetRunnerBehind(runner, 0)) {
        int testBase = -1;
        HasBaseForRunnerTest(1, runner, &testBase);
        int runnerBase = runner->GetAdvanceBase();
        COORD3 position = Flatten(runner->GetPosition());
        COORD3 way = testBase == base && base != BASE_HOME ? GetBasePosition(base + 1) : position;
        float angle = HeadingTo(basePoint, way) * 57.295773f;
        float turn = WrapDegrees(throwAngle - angle);
        COORD3 nearest = NearestPointOnSegment(from, basePoint, position, 0.0f, 1.0f, 0);
        float distance = FlatLengthSquared(Subtract(nearest, position));
        bool counts = false;
        if (distance < gRunnerNearThrowDistanceSquared || runnerBase == base)
            counts = true;
        else if (runner->IsLiveRunner() == 1 && runnerBase == base - 1)
            counts = true;
        if (counts == true) {
            bool better = false;
            if (!best.mRunner
                || (runnerBase == base
                    && ((best.mBase != runnerBase && best.mDistance > gRunnerForBaseDistanceSquared)
                        || distance < best.mDistance))
                || (best.mBase != base && distance < best.mDistance))
                better = true;
            if (better == true) {
                best.mRunner = runner;
                best.mTestBase = testBase;
                best.mBase = runnerBase;
                best.mDistance = distance;
                best.mTurn = turn;
            }
        }
    }
    return best;
}

// Chooses the side of a throw by the runner. When the receiver runs along with the runner, a throw
// within 30 degrees of the runner's way goes to the runner's side of its line, and a wider one to
// the other side and is caught behind the base. Else, with a runner right on the line, it goes to
// the side the receiver comes from, or to the left for a left-handed thrower when that is not
// known. With a runner within 30 degrees it goes to the side away from them. The receiver of a
// close throw stands close to the base.
ThrowSide cLivePlayAI::ChooseThrowSide(cPlayer* thrower, cPlayer* player, int base,
                                       const COORD3& from, const COORD3& basePoint,
                                       const COORD3& position, const RunnerInWay& runner,
                                       int close, int dodge)
{
    ThrowSide side;
    if (dodge == 1 && IsBesideRunner(player, base, from, basePoint, runner) == 1) {
        if (Abs(runner.mTurn) < gRunnerSideTurn) {
            side.SetSides(runner.mTurn > 0.0f ? THROW_SIDE_RIGHT : THROW_SIDE_LEFT);
        } else {
            side.SetSides(runner.mTurn > 0.0f ? THROW_SIDE_LEFT : THROW_SIDE_RIGHT);
            side.SetStand(THROW_STAND_BEHIND);
        }
    } else {
        if (runner.mDistance < gRunnerInWayDistanceSquared
            && Abs(runner.mTurn) < gRunnerInWayTurn) {
            if (position == gNoCoords) {
                side.SetSides(thrower->IsLeftHanded() == 1 ? THROW_SIDE_LEFT : THROW_SIDE_RIGHT);
            } else {
                COORD3 throwWay = GetGroundPoint(Subtract(from, basePoint));
                float throwAngle = GetHeading(throwWay) * 57.295773f;
                COORD3 way = GetGroundPoint(Subtract(position, basePoint));
                float angle = GetHeading(way) * 57.295773f;
                float turn = WrapDegrees(angle - throwAngle);
                side.SetSides(turn > 0.0f ? THROW_SIDE_LEFT : THROW_SIDE_RIGHT);
            }
        } else if (Abs(runner.mTurn) < gRunnerSideTurn) {
            side.SetSides(runner.mTurn > 0.0f ? THROW_SIDE_LEFT : THROW_SIDE_RIGHT);
        }
        if (close == 1)
            side.SetStand(THROW_STAND_CLOSE);
    }
    return side;
}

// Whether a fielder and the runner reach a base side by side: both more than 6 feet from it, on
// the same side of the throw, the fielder at least as far round from its line as the runner less
// 5 degrees, and less than a quarter of a second apart. Never for a runner whose test gives them
// the base, nor in a live play that started the third way.
bool cLivePlayAI::IsBesideRunner(cPlayer* player, int base, const COORD3& from,
                                 const COORD3& basePoint, const RunnerInWay& runner)
{
    if (mSituation.mUnk4 == 3)
        return false;
    bool beside = false;
    if (runner.mTestBase != base) {
        COORD3 playerWay = Subtract(Flatten(player->GetPosition()), basePoint);
        COORD3 runnerWay = Subtract(Flatten(runner.mRunner->GetPosition()), basePoint);
        if (GroundLengthSquared(playerWay) > 72.0f * 72.0f
            && GroundLengthSquared(runnerWay) > 72.0f * 72.0f) {
            COORD3 throwWay = GetGroundPoint(Subtract(from, basePoint));
            float throwAngle = GetHeading(throwWay) * 57.295773f;
            float playerAngle = GetHeading(playerWay) * 57.295773f;
            float playerTurn = WrapDegrees(playerAngle - throwAngle);
            float runnerAngle = GetHeading(runnerWay) * 57.295773f;
            float runnerTurn = WrapDegrees(runnerAngle - throwAngle);
            bool same = false;
            if (runnerTurn < 0.0f && playerTurn < 0.0f && playerTurn < runnerTurn + 5.0f)
                same = true;
            if (runnerTurn > 0.0f && playerTurn > 0.0f && playerTurn > runnerTurn - 5.0f)
                same = true;
            if (same == true) {
                const float near = 0.25f;
                float playerTime = player->GetRunTime(basePoint, 3, 6);
                float runnerTime = runner.mRunner->GetRunTime(GetBasePosition(base), 3, 6);
                if (Abs(playerTime - runnerTime) < near)
                    beside = true;
            }
        }
    }
    return beside;
}

// Works out where a fielder catches a throw to a base, clear of a runner: 30 inches from the base
// toward the ball, 12 inches for a close throw, or 54 inches behind it. The side of the throw
// turns that way to the left or right. For plays 2 and 3 the fielder stays on the base.
CoverageJobSpot cLivePlayAI::GetThrowSpot(cBallActor* ball, cPlayer* thrower, cPlayer* player,
                                          int base, int play, const COORD3& position, int kind,
                                          int dodge)
{
    COORD3 basePoint = GetBasePosition(base);
    CoverageJobSpot result;
    float time = 0.0f;
    COORD3 from = PredictThrowOrigin(ball, player, base, &time);
    COORD3 way = Subtract(from, basePoint);
    COORD3 spot = basePoint;
    int steal = kind == 5 || kind == 6 || kind == 10;
    result.mSide = PlanThrowSide(thrower, player, ball, from, base, position, steal, dodge);
    COORD3 up = gUnitY;
    COORD3 toward = Normalize(GetGroundPoint(way));
    COORD3 across = Normalize(CrossProduct(up, toward));
    if (play == 2 || play == 3) {
        COORD3 offset = gZeroCoord3;
        switch (result.mSide.mStandSide) {
        case THROW_SIDE_LEFT:
            offset = across;
            break;
        case THROW_SIDE_RIGHT:
            offset = Negate(across);
            break;
        }
    } else {
        float front = 30.0f;
        float close = 12.0f;
        float behind = 54.0f;
        COORD3 offset = gZeroCoord3;
        switch (result.mSide.mStand) {
        case THROW_STAND_FRONT:
        case THROW_STAND_CLOSE:
            switch (result.mSide.mStandSide) {
            case THROW_SIDE_NONE:
                offset = toward;
                break;
            case THROW_SIDE_LEFT:
                offset = Normalize(Add(toward, Scale(across, 3.0f)));
                break;
            case THROW_SIDE_RIGHT:
                offset = Normalize(Subtract(toward, Scale(across, 3.0f)));
                break;
            }
            if (result.mSide.mStand == THROW_STAND_FRONT)
                AddTo(spot, Scale(offset, front));
            else
                AddTo(spot, Scale(offset, close));
            break;
        case THROW_STAND_BEHIND:
            switch (result.mSide.mStandSide) {
            case THROW_SIDE_NONE:
                offset = Negate(toward);
                break;
            case THROW_SIDE_LEFT:
                offset = Normalize(Add(Scale(toward, -2.0f), across));
                break;
            case THROW_SIDE_RIGHT:
                offset = Normalize(Add(Scale(toward, -2.0f), Negate(across)));
                break;
            }
            AddTo(spot, Scale(offset, behind));
            break;
        }
    }
    result.mPoint = spot;
    result.mFrom = way;
    return result;
}

// Works out a fielder's catch of a throw before it is made: how many seconds it takes, and where
// the glove meets the ball. With no point to catch at, the fielder catches standing where they
// are. For play 7 the ball is caught at the point, for the others the fielder goes to the point.
int cLivePlayAI::PredictCatch(cPlayer* thrower, cPlayer* fielder, int base, int play, int sides,
                              int spot, int miss, COORD3 point, COORD3 facing, float* time,
                              COORD3* glove, int quick, int unused)
{
    int found;
    if (point == gNoCoords) {
        cPlayerAction* action = fielder->TakePooledActions(1);
        action->StartCatch()->SetStanding();
        action->SetPace(kPaceSprint);
        float eventTime = 0.0f;
        found = action->PredictEvent(&eventTime, glove, 0, 0);
        ReturnOwnedActionChain(action);
        *time = eventTime;
    } else {
        cBasePlaySetup setup;
        setup.mUnk20 = play;
        setup.mUnk28 = spot;
        setup.mUnk2C = miss;
        setup.mUnk24 = sides;
        setup.mThrower = thrower;
        int pace;
        if (play == 7) {
            pace = kPaceRun;
            setup.mUnk10 = point;
            setup.mBasePoint = gNoCoords;
        } else {
            pace = kPaceSprint;
            setup.mBasePoint = point;
            setup.mUnk10 = gNoCoords;
        }
        setup.mHeading = GetHeading(facing);
        cPlayerAction* action = fielder->TakePooledActions(1);
        cCatchGoal* goal = action->StartCatch();
        goal->SetPace(pace);
        goal->SetAllowance(9);
        goal->SetBasePlay(setup);
        found = goal->GetCatchAtBase(time, glove, quick, 0, unused);
        ReturnOwnedActionChain(action);
    }
    return found;
}

// Stops at the first qualifying runner, starting with the lead runner.
int FielderPlaySelection::HasRunnerForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1) {
            result = true;
            break;
        }
    }
    return result;
}

// Counts runners that satisfy the requested play test.
int FielderPlaySelection::CountRunnersForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    int count = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1)
            ++count;
    }
    return count;
}

// Selects the runner check that applies to the current play evaluation.
int FielderPlaySelection::MatchesRunnerTest(int mode, cPlayer* player)
{
    switch (mode) {
    case 0:
        return player->IsLiveRunner();
    case 1: {
        bool qualifies = false;
        if (player->IsLiveRunner() == 1 && player->mSlot != 9)
            qualifies = true;
        return qualifies;
    }
    case 2:
        return player->CanTrackBase();
    case 3:
        return player->CanBePutOut();
    case 4:
        return player->CanBeChased();
    }
    return 0;
}

// Finds the runner bound for a base whose arrival is closest to a time.
bool FielderPlaySelection::FindClosestRunnerInTime(float time, int base, cPlayer** closest,
                                                   float* arrival)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* runner = runners->GetLeadingRunnerBySlot();
    *closest = 0;
    float best = 99999.0f;
    for (; runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerBaseTest(2, runner, base) == 1 ||
            MatchesRunnerBaseTest(4, runner, base) == 1) {
            float runTime = runners->EstimateRunnerTime(runner->mSlot, base);
            int forceBase = runner->GetForceBase(0);
            if (forceBase != -1 && forceBase != base)
                runTime = runners->EstimateRunnerTime(runner->mSlot, forceBase) * 2.0f;
            float difference = time - runTime;
            if (Abs(difference) < Abs(best)) {
                *arrival = runTime;
                best = difference;
                *closest = runner;
            }
        }
    }
    return *closest != 0;
}

// Finds the first qualifying runner for a base and reports the runner when requested.
bool FielderPlaySelection::HasRunnerForBaseTest(int mode, int base, cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerBaseTest(mode, runner, base) == 1) {
            result = true;
            if (selected)
                *selected = runner;
            break;
        }
    }
    return result;
}

// Finds the first base a runner passes a test for and reports it when requested.
bool FielderPlaySelection::HasBaseForRunnerTest(int mode, cPlayer* runner, int* base)
{
    bool result = false;
    for (FieldBase i = BASE_FIRST; i <= BASE_HOME; ++i) {
        if (MatchesRunnerBaseTest(mode, runner, i) == 1) {
            result = true;
            if (base)
                *base = i;
            break;
        }
    }
    return result;
}

// Selects the check of a runner against a base that applies to the current play evaluation.
int FielderPlaySelection::MatchesRunnerBaseTest(int mode, cPlayer* runner, int base)
{
    switch (mode) {
    case 0: {
        cPlayerRunner& state = *runner;
        return state.IsSafe() && state.mInt3C == base;
    }
    case 1: {
        cPlayerRunner& state = *runner;
        return state.IsSafe() && state.mInt3C == base && base != BASE_HOME &&
               base == state.mTargetBase && state.mInt5B4 != 17;
    }
    case 2: {
        cPlayerRunner& state = *runner;
        return state.CanBePutOut() == 1 &&
               (state.mInt30 == base || state.GetAdvanceBase() == base);
    }
    case 3: {
        cPlayerRunner& state = *runner;
        if (state.IsLiveRunner() == 1) {
            if (base == BASE_FIRST) {
                if (state.mTargetBase == -1)
                    return true;
            } else {
                if (state.mTargetBase == base - 1)
                    return true;
            }
        }
        return false;
    }
    case 4:
        return runner->GetForceBase(0) == base;
    case 5:
        return IsRunnerNearBase(runner, base);
    case 6:
        return runner->mTargetBase == base;
    }
    return false;
}

// Reports the first trackable runner and gives its destination base when available.
int FielderPlaySelection::FindLeadingRunnerDestination(cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->CanTrackBase() == 1) {
            result = runner;
            break;
        }
    }
    if (result == 0)
        return -1;
    *selected = result;
    cPlayerRunner* state = result;
    if (state->CanBePutOut() == 1)
        return state->GetAdvanceBase();
    if (state->mTargetBase <= 2)
        return state->mTargetBase + 1;
    return -1;
}

// Finds the first runner eligible for tracking without a base command.
cPlayer* FielderPlaySelection::FindLeadingRunnerWithoutBaseCommand()
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->CanBePutOut() == 1) {
            result = runner;
            break;
        }
    }
    return result;
}

// Whether a runner can be put out at a base: they have left it, or are on their way to it. How far
// along they have to be depends on where they are bound.
int FielderPlaySelection::IsRunnerNearBase(cPlayer* runner, int base)
{
    bool near = false;
    if (runner && runner->IsLiveRunner() == 1) {
        cPlayerRunner& state = *runner;
        float progress;
        int from;
        int to;
        if (mScene->mUnk700->mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &from, &to) ==
            1) {
            int forceBase = state.GetForceBase(0);
            int goal = state.GetAdvanceBase();
            if (goal == -1)
                goal = to;
            if (forceBase != -1 && forceBase < from && (from != BASE_HOME || to != BASE_FIRST)) {
                from = forceBase;
                to = forceBase + 1;
                goal = forceBase;
                progress = 1.0f;
            }
            if (from == base) {
                if (goal == base || goal == -1 || forceBase == base) {
                    if (progress < 0.8f)
                        near = true;
                } else if (forceBase != to) {
                    if (progress < 0.3f)
                        near = true;
                }
            } else if (to == base) {
                if (goal == to || goal == -1) {
                    if (progress > 0.2f)
                        near = true;
                } else if (progress > 0.7f) {
                    near = true;
                }
            }
        }
    }
    return near;
}

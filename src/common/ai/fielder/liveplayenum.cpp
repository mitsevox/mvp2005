// liveplayenum.cpp: chooses the play the fielders make (EA's
// /mvp2004/source/common/ai/fielder/liveplayenum.cpp, first named at 0x80207B00). Its edges are not
// in the binary.
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/clamp.h"

extern "C" void fn_8020D5D4(FielderSlotRules* rules, cBallActor* ball, cPlayer* fielder,
                            const float* delay, BallMeetingPoint* meeting);
extern "C" int fn_8020B944(FieldingPredictor* predictor, cFielderCommandSet* commands);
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
            mSituation.mOutCandidates.mEntries[0].mUnk1C = chance->mUnk24;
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
            mSituation.mOutCandidates.mEntries[0].mUnk1C = chance->mUnk24;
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

// Restarts the predictions for each fielder.
void FieldingPredictor::ResetPositions()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mPredictions.mPositions[it.GetPosition()].Reset();
}

// Works out where a fielder can meet the ball, delay seconds from now at the earliest, and whether
// that is in the air. When it is not, it also works out whether being a second quicker would do.
// Last it says whether they are late by less than a second.
void FieldingPredictor::FindMeetingPoint(cBallActor* ball, cPlayer* fielder, const float* delay,
                                         BallMeetingPoint* meeting)
{
    meeting->mInAir = 0;
    fn_8020D5D4(this, ball, fielder, delay, meeting);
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
        cPlayerPart58C* movement = runner;
        if (movement->mFlag04_2 || movement->IsDoneRunning() == 1 || !movement->IsLiveRunner() ||
            movement->mInt40 != -1)
            continue;
        forecast->mPlayer = runner;
        mSituation.mEstimates.mRunnerCount++;
        forecast->mLastBase = movement->mTargetBase;
        mSituation.mEstimates.mUnk18++;
        forecast->mForceBase = movement->GetForceBase(0);
        forecast->mBase = movement->Unk80255028();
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
        mPlay = fn_8020B944(this, commands);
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

// Picks the cover for a pitch nobody hit: a steal, the batter running on a dropped third strike,
// or a loose ball.
int FieldingPredictor::ChooseMode2Action()
{
    int play = 1;
    if (mScene->mUnk700->mRunnerAI->HasStealStarted() == 1) {
        int base = FindStealBase();
        if (base == -1)
            base = BASE_HOME;
        const int plays[NUM_BASES] = { 1, 57, 58, 59 };
        play = plays[base];
        cStealPlayStartedEvent event;
        event.SetBase(base);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    } else if (mScene->mUnk700->GetBatterRunning() == 1) {
        play = 68;
        if (mScene->mBall->mAttachedPlayer == mScene->mPlayers[INFIELD_CATCHER])
            play = 67;
    } else if (mScene->mUnk700->mCatchCode != PITCH_CATCH_NONE) {
        play = 67;
    }
    return play;
}

// Mode 4 always queues the same action code.
int FieldingPredictor::ChooseMode4Action()
{
    return 0x42;
}

// Mode 3 selects an action by base, using the second base when none was recorded.
int FieldingPredictor::ChooseMode3Action()
{
    int base = mPredictions.mAction.mBase;
    if (base == -1)
        base = 1;

    int play;
    if (mPredictions.mAction.mStealing == 1) {
        const int plays[NUM_BASES] = { 1, 60, 61, 62 };
        play = plays[base];
    } else {
        const int plays[NUM_BASES] = { 63, 64, 65, 1 };
        play = plays[base];
    }
    return play;
}

// How deep a batted ball is hit: 2 in the infield, 1 to the shallow outfield and 0 past it. With
// given set it goes by the point, and the limits are 60 and 210 feet from home. Otherwise it goes
// by the spot worked out for the ball, and they are 90 and 230 feet. A ball past the second limit
// also counts as 1 when the fielder who gets it has it within 4.3 seconds, or when the point is
// given and nobody is found to get it. A ball without given set that is still 0, goes over the
// wall and comes with a point of all zeros is 3.
int FieldingPredictor::GetHitDepth(int given, const COORD3* point)
{
    cPlayerFieldingTuning* tuning = GetDefender(INFIELD_PITCHER)->GetFieldingTuning();
    int depth;
    if (given == 1) {
        float distance = GroundLengthSquared(*point);
        if (distance < FEET_SQUARED(tuning->GetGivenInfieldFeet()))
            depth = 2;
        else if (distance < FEET_SQUARED(tuning->GetGivenShallowFeet()))
            depth = 1;
        else
            depth = 0;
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
                depth = 1;
        }
    } else {
        float distance = GroundLengthSquared(mPredictions.mUnk568);
        if (distance < FEET_SQUARED(tuning->GetInfieldFeet()))
            depth = 2;
        else if (distance < FEET_SQUARED(tuning->GetShallowFeet()))
            depth = 1;
        else
            depth = 0;
        if (!depth) {
            float time = mPredictions.mPositions[mPredictions.mUnk448[0].mSlot].mUnk44;
            time -= mScene->GetFrameTime();
            if (time < tuning->GetShallowTime())
                depth = 1;
            if (!depth && mScene->mBall->GetOverWallTime() != -1.0f && Same(*point, gZeroCoord3))
                depth = 3;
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

// fn_8020D5D4 looks for the place where a fielder meets a slow ball: one that a second from now
// goes slower than 15 feet a second. It tries the ball's place at 14 times, a tenth of a second
// apart, for one that the ball is still within two and a half feet of when the fielder gets there.
float gSlowBallSpeedSquared = FEET_SQUARED(15.0f);
float gSlowBallTime = 1.0f;
int gSlowBallTries = 15;
float gSlowBallReach = 2.5f; // feet
float gSlowBallStep = 0.1f;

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
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetUnk40(10);
    float time = 0.0f;
    int found = action->PredictEvent(&time, point, 0, 0);
    if (throwSpeed)
        *throwSpeed = goal->GetThrowSpeed();
    if (found == 1) {
        if (point && point->y == -1000.0f)
            *point = ball->mPosition;
    } else {
        Unk80205684();
    }
    ReturnOwnedActionChain(action);
    result = time;
    return result;
}

// The quicker estimate of when a fielder's throw to a point leaves their hand.
float cLivePlayAI::ApproximateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                           const COORD3& target, int hurry, int kind,
                                           COORD3* point, float* throwSpeed)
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
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetUnk40(10);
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
    cActionGoalUnk5* goal = action->StartThrow();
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
        action->SetUnk38(setup);
        action->SetUnk34(setup);
        action->SetUnk40(10);
        if (!action->PredictEvent(&time, 0, 0, 0))
            Unk80205684();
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
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    goal->SetUnk38(kPaceSprint);
    goal->SetUnk34(kPaceSprint);
    goal->SetUnk40(9);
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

// What fn_8020F31C and fn_8020F6A4 go by when they look for a runner in the way of a throw:
// distances from the runner, squared, and how far the runner is to the side of the throw, in
// degrees. Nothing reads the last one.
float gRunnerInWayDistanceSquared = FEET_SQUARED(1.5f);
float gRunnerAtBaseDistanceSquared = FEET_SQUARED(4.0f);
float gRunnerNearThrowDistanceSquared = FEET_SQUARED(15.0f);
float gRunnerInWayTurn = 3.0f; // degrees
float gRunnerSideTurn = 30.0f; // degrees
float gUnk8061D134 = 100.0f;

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
        action->SetUnk38(kPaceSprint);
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
        goal->SetUnk38(pace);
        goal->SetUnk40(9);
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
        return player->Unk80254B60();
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
        cPlayerPart58C& state = *runner;
        return state.IsSafe() && state.mInt3C == base;
    }
    case 1: {
        cPlayerPart58C& state = *runner;
        return state.IsSafe() && state.mInt3C == base && base != BASE_HOME &&
               base == state.mTargetBase && state.mInt5B4 != 17;
    }
    case 2: {
        cPlayerPart58C& state = *runner;
        return state.Unk80254B60() == 1 &&
               (state.mInt30 == base || state.Unk80255028() == base);
    }
    case 3: {
        cPlayerPart58C& state = *runner;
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
    cPlayerPart58C* state = result;
    if (state->Unk80254B60() == 1)
        return state->Unk80255028();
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
        if (runner->Unk80254B60() == 1) {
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
        cPlayerPart58C& state = *runner;
        float progress;
        int from;
        int to;
        if (mScene->mUnk700->mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &from, &to) ==
            1) {
            int forceBase = state.GetForceBase(0);
            int goal = state.Unk80255028();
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

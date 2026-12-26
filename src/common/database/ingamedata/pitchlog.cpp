// pitchlog.cpp: the log of a game's pitches and plate appearances. The file's name is ours.
#include "common/database/ingamedata/pitchlog.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/database/ingamedata/backend.h"
#include "gc/exception/maingameloop.h"
#include "common/render/debugtext.h"

#include <cmath>
#include <string.h>

int ReportDebugMessage(const char* format, ...);

// The results of a pitch and of a play. No code reads the names.
const char* gPitchResultNames[8] = {
    "NONE", "UNINITIALIZED", "NONE", "STRIKE", "STRIKESWING", "BALL", "CONTACT_FOUL", "CONTACT_FAIR",
};
const char* gPlayResultNames[18] = {
    "None", "Error", "Foul", "Flyball", "Groundout", "Fielderschoice", "Double Play", "FoulOut", "Single",
    "Double", "Triple", "Homerun", "Walk", "IntentionalWalk", "HitByPitch", "Strikeout", "Sacrifice Hit",
    "Umpire Ruling",
};

// The scene of the game being played, or 0 when what is played is not a whole game.
cTPScene* GetGameScene()
{
    if (!gGameLoop)
        return 0;
    cTPScene* scene = gFirstGameLoop->mScenes[0];
    if (scene)
        return scene->mMode ? 0 : scene;
    return 0;
}

// Whether the batter let the pitch go.
static int IsPitchTaken(int result)
{
    int taken = 1;
    switch (result) {
    case PITCH_STRIKESWING:
    case PITCH_CONTACT_FOUL:
    case PITCH_CONTACT_FAIR:
        taken = 0;
        break;
    case PITCH_NONE:
    case PITCH_UNINITIALIZED:
    case PITCH_STRIKE:
    case PITCH_BALL:
        break;
    }
    return taken;
}

// Whether a pitch crossed the plate in the strike zone.
static int IsInStrikeZone(COORD2 location)
{
    return abs(location.x) <= 1.0f && abs(location.y) <= 1.0f;
}

// Whether the batter swung at a pitch. A strike outside the zone must have been swung at.
static int IsPitchSwungAt(int result, int inStrikeZone)
{
    int swung = 0;
    int taken = IsPitchTaken(result);
    if ((!inStrikeZone && (result == PITCH_STRIKE || result == PITCH_STRIKESWING)) || !taken)
        swung = 1;
    return swung;
}

// Empties a record for the next pitch.
void cPitchRecord::Clear()
{
    mSide = 0;
    mResult = PITCH_NONE;
    mPitcherID = 0;
    mBatterID = 0;
    mLocation = gZeroCoord2;
    mPitch = 0;
    mInStrikeZone = 0;
}

// Starts with no plate appearances.
cAtBatList::cAtBatList()
{
    Clear();
}

// Empties the list.
void cAtBatList::Clear()
{
    for (int i = 0; i < MAX_AT_BATS; ++i)
        mAtBats[i].Clear();
    mCount = 0;
    mBatterID = 0;
    mUnk7D8 = 2;
    mWrapped = 0;
}

// Does nothing. A new plate appearance calls it.
void cAtBatList::Unk80087D08()
{
}

// Counts a pitch to the batter now at the plate.
void cAtBatList::AddPitch(int side, int batterID, int pitch)
{
    if (GetGameScene())
        ++mAtBats[mCount - 1].mPitchCount;
}

// A batter comes to the plate. An appearance that saw no pitch and had no result is used again.
void cAtBatList::StartAtBat(int side, int batterID, int firstPitch)
{
    int index = mCount - 1;
    if (mAtBats[index].mPitchCount || mAtBats[index].mResult)
        index = AddAtBat();
    if (index > MAX_AT_BATS - 1)
        index = MAX_AT_BATS - 1;
    mAtBats[index].mPitchCount = 0;
    mAtBats[index].mSide = side;
    mAtBats[index].mBatterID = batterID;
    mAtBats[index].mFirstPitch = firstPitch;
    mAtBats[index].mResult = 0;
    mBatterID = batterID;
    Unk80087D08();
}

// How many times a batter has come to the plate.
int cAtBatList::GetAtBatCount(int side, int batterID) const
{
    int count = 0;
    for (unsigned int i = 0; i < mCount; ++i) {
        if (side == mAtBats[i].mSide && mAtBats[i].mBatterID == batterID)
            ++count;
    }
    return count;
}

// A batter's plate appearance by its number, the first being 0, or 0 when there is none.
cAtBat* cAtBatList::GetAtBat(int side, int batterID, int number)
{
    unsigned int i;
    int found = 0;
    for (i = 0; i < mCount; ++i) {
        if (side == mAtBats[i].mSide && mAtBats[i].mBatterID == batterID) {
            if (found == number)
                return &mAtBats[i];
            ++found;
        }
    }
    return 0;
}

// The log has dropped its first pitches: drops the plate appearances they belong to and moves the
// others' first pitches down.
void cAtBatList::OnPitchesRemoved(unsigned int count)
{
    unsigned int first = 0;
    for (unsigned int i = 0; i < mCount; ++i) {
        if (mAtBats[i].mFirstPitch < count) {
            first = i;
        } else {
            ++first;
            break;
        }
    }
    for (unsigned int i = first; i < MAX_AT_BATS; ++i) {
        mAtBats[i - first] = mAtBats[i];
        mAtBats[i - first].mFirstPitch -= cPitchLog::PITCHES_REMOVED;
    }
    mCount -= first;
}

// Notes what the plate appearance came to.
void cAtBatList::SetResult(int result)
{
    mAtBats[mCount - 1].mResult = result;
}

// Takes the next place in the list and returns its index.
int cAtBatList::AddAtBat()
{
    ++mCount;
    if (mCount > MAX_AT_BATS) {
        mCount = 1;
        mWrapped = 1;
    }
    return mCount - 1;
}

// Makes room for the pitches of a long game.
cPitchLog::cPitchLog() : mBackend(0)
{
    mPitches = new ((cMemHeap*)0) cPitchRecord[MAX_PITCHES];
    Clear();
}

// Does nothing. The end of every steal calls it.
void cPitchLog::OnStealAttempt(cPlayer* runner, cPlayer* catcher, int base, int safe)
{
}

// Does nothing. The strategy of the club at bat calls it with a choice it has made.
void cPitchLog::Unk80088020(int unk)
{
}

// Logs a pitch. When the log is full its first pitches go.
void cPitchLog::AddPitch(int side, int pitcherID, int batterID, COORD2 location, int pitch)
{
    if (mCount < MAX_PITCHES - 1) {
        mLastIndex = mCount++;
    } else {
        ReportDebugMessage(" *** WARNING!!! Ran outta room to record more pitches, deleting the first!\n");
        ReportDebugMessage("                This is pitch number %d\n", mLastIndex);
        for (int to = 0, from = PITCHES_REMOVED; to < MAX_PITCHES - PITCHES_REMOVED; ++to, ++from)
            mPitches[to] = mPitches[from];
        mCount = MAX_PITCHES - PITCHES_REMOVED;
        mLastIndex = mCount - 1;
        mAtBats.OnPitchesRemoved(PITCHES_REMOVED);
    }
    mPitches[mLastIndex].Clear();
    mPitches[mLastIndex].mSide = side;
    mPitches[mLastIndex].mPitcherID = pitcherID;
    mPitches[mLastIndex].mBatterID = batterID;
    mPitches[mLastIndex].mLocation = location;
    mPitches[mLastIndex].mPitch = pitch;
    int last = mLastIndex;
    mPitches[last].mInStrikeZone = IsInStrikeZone(location);
    mAtBats.AddPitch(side, batterID, mLastIndex);
    UpdatePitchRepetition(pitcherID, batterID);
    FindObviousPitch();
    mSkipPitch = 0;
}

// Logs a pitch as it leaves the pitcher's hand.
void cPitchLog::OnPitchReleased(int side, int pitcherID, int batterID, cPitchReleasedEvent* event)
{
    AddPitch(side, pitcherID, batterID, event->mLocation, event->mPitch);
}

// The pitches a club has thrown.
int cPitchLog::GetPitchCount(int side) const
{
    int count = 0;
    for (unsigned int i = 0; i < mCount; ++i) {
        if (mPitches[i].mSide != side)
            ++count;
    }
    return count;
}

// What the plate appearance came to, or the one before it while it goes on.
int cPitchLog::GetLastPlayResult() const
{
    int last = mAtBats.GetCount() - 1;
    if (last < 0)
        return 0;
    if (mAtBats[last].mResult)
        return mAtBats[last].mResult;
    return last > 0 ? mAtBats[last - 1].mResult : 0;
}

// The batters hit by a pitch, by either club.
int cPitchLog::CountHitBatters() const
{
    int count = 0;
    unsigned int total = mAtBats.GetCount();
    for (unsigned int i = 0; i < total; ++i) {
        if (mAtBats[i].mResult == PLAY_HIT_BY_PITCH)
            ++count;
    }
    return count;
}

// The batters a pitcher has hit. side is the pitcher's club.
int cPitchLog::GetBattersHitByPitcher(int side, int pitcherID) const
{
    int count = 0;
    unsigned int total = mAtBats.GetCount();
    for (unsigned int i = 0; i < total; ++i) {
        const cAtBat& atBat = mAtBats[i];
        if (atBat.mResult == PLAY_HIT_BY_PITCH && atBat.mSide != side
            && mPitches[atBat.mFirstPitch + atBat.mPitchCount - 1].mPitcherID == pitcherID)
            ++count;
    }
    return count;
}

// The pitches a pitcher has thrown.
int cPitchLog::GetPlayerPitchCount(int pitcherID, int side) const
{
    int count = 0;
    for (unsigned int i = 0; i < mCount; ++i) {
        if (mPitches[i].mPitcherID == pitcherID && mPitches[i].mSide != side)
            ++count;
    }
    return count;
}

// Counts the walks, the hits and the hit batters of the half-inning, back from the last plate
// appearance to where the other club was at bat.
void cPitchLog::GetInningCounts(int* walks, int* hits, int* hitBatters)
{
    *hitBatters = 0;
    *hits = 0;
    *walks = 0;
    cTPScene* scene = GetGameScene();
    if (!scene)
        return;
    int side = scene->mBackend->mGame.mState->GetBattingSide();
    int i, last;
    i = last = mAtBats.GetCount() - 1;
    while (mAtBats[i].mSide == side && mAtBats[i].mBatterID) {
        int result = mAtBats[i].mResult;
        if (result == PLAY_WALK || result == PLAY_INTENTIONAL_WALK)
            ++*walks;
        else if (result == PLAY_HIT_BY_PITCH)
            ++*hitBatters;
        else if (result >= PLAY_SINGLE && result <= PLAY_HOME_RUN)
            ++*hits;
        if (i == 0)
            i = cAtBatList::MAX_AT_BATS - 1;
        else
            --i;
        if (i == last)
            break;
    }
}

// How much of what it was thrown outside the zone a club has swung at. swings gets the number, and
// the count stops at limit, or takes the whole game below 0.
float cPitchLog::GetChaseRate(int side, int* swings, int limit) const
{
    if (mCount) {
        if (limit < 0)
            limit = mCount;
        unsigned int balls = 0;
        *swings = 0;
        for (unsigned int i = 0; i < mCount; ++i) {
            if (mPitches[i].mSide == side && !mPitches[i].mInStrikeZone) {
                int swung = IsPitchSwungAt(mPitches[i].mResult, 0);
                ++balls;
                if (swung) {
                    ++*swings;
                    if (*swings >= limit)
                        break;
                }
            }
        }
        if (balls)
            return (float)*swings / (float)balls;
    }
    return 0.0f;
}

// How many times a batter has come to the plate.
int cPitchLog::GetAtBatCount(int side, int batterID) const
{
    return mAtBats.GetAtBatCount(side, batterID);
}

// Where a club's pitches cross the plate on average, from side to side, and how many there are.
// Location grows towards the outside for a right-handed batter and a left-handed one alike.
void cPitchLog::GetAveragePitchSide(int side, int* count, float* location)
{
    if (GetGameScene()) {
        int thrown = 0;
        unsigned int total = GetCount();
        float sum = 0.0f;
        for (unsigned int i = 0; i < total; ++i) {
            if (GetSide(i) == side) {
                int pitcherID = GetPitcherID(i);
                int batterID = GetBatterID(i);
                ++thrown;
                int otherSide = side == 0;
                int pitcher = mBackend->mGame.mState->GetTeam(side)->FindRosterIndex(pitcherID, 1);
                int batter = mBackend->mGame.mState->GetTeam(otherSide)->FindRosterIndex(batterID, 1);
                int throws = mBackend->mGame.mState->GetTeam(side)->GetThrowingHand(pitcher);
                int bats = mBackend->mGame.mState->GetTeam(otherSide)->GetBattingHand(batter);
                if (bats == 2)
                    bats = throws == 0;
                float x = GetLocation(i).x;
                if (bats == 1)
                    x = -x;
                sum += x;
            }
        }
        if (thrown > 0)
            sum /= (float)thrown;
        *location = sum;
        *count = thrown;
    }
}

// Whether the batter stands on the side of the plate that mirrors a pitch's location.
int cPitchLog::IsMirrored(int pitcherID, int side, int batterID) const
{
    int otherSide = side == 0;
    int pitcher = mBackend->mGame.mState->GetTeam(side)->FindRosterIndex(pitcherID, 1);
    int batter = mBackend->mGame.mState->GetTeam(otherSide)->FindRosterIndex(batterID, 1);
    int throws = mBackend->mGame.mState->GetTeam(side)->GetThrowingHand(pitcher);
    int bats = mBackend->mGame.mState->GetTeam(otherSide)->GetBattingHand(batter);
    if (bats == 2)
        bats = throws == 0;
    return bats == 1;
}

// Looks at the pitcher's last ten pitches or so. When most were the same kind as this one, or went
// to the same place, a user who pitches is told so and the CPU batter can use it.
void cPitchLog::FindObviousPitch()
{
    mObviousPitch = 0;
    cTPScene* scene = GetGameScene();
    if (!scene)
        return;
    int count = GetCount();
    int side = GetScene()->mBackend->mGame.mState->mState.GetFieldingSide();
    if (GetLastIndex() >= MAX_PITCHES)
        return;
    int pitch = GetPitch(-1);
    COORD2 location = GetLocation(-1);
    int pitcherID = GetPitcherID(-1);
    if (IsMirrored(pitcherID, side, GetBatterID(-1)))
        location.x = -location.x;
    int compared = 0;
    int samePitch = 0;
    int sameLocation = 0;
    for (int i = count - 2; i >= 0; --i) {
        if (GetSide(i) == side && GetPitcherID(i) == pitcherID) {
            COORD2 other = GetLocation(i);
            ++compared;
            int otherPitch = GetPitch(i);
            if (IsMirrored(GetPitcherID(i), side, GetBatterID(i)))
                other.x = -other.x;
            if (pitch != 3 && pitch == otherPitch)
                ++samePitch;
            float distance = Length(Subtract(location, other));
            if (distance < 0.4f)
                ++sameLocation;
        }
        if (compared > 10)
            break;
    }
    if (scene->GetControllerSlot(scene->GetPitchingSide()) == -1)
        return;
    if (samePitch > 7) {
        ShowDebugText(3.0f, 0.6f, 0.3f, "Obvious pitch - type");
        mObviousPitch = 1;
    }
    if (sameLocation > 7) {
        ShowDebugText(3.0f, 0.6f, 0.34f, "Obvious pitch - location");
        mObviousPitch = 1;
    }
}

// Works out how much the last pitch was like the pitcher's last few of its kind. Those to the same
// batter count twice as much as the others, and the ones to the same place more again.
void cPitchLog::UpdatePitchRepetition(int pitcherID, int batterID)
{
    cTPScene* scene = GetGameScene();
    if (!scene)
        return;
    unsigned int count = GetCount();
    unsigned int limit;
    if (count > 5)
        limit = 5;
    else
        limit = count;
    int sameBatter = 0;
    int last = GetLastIndex();
    int others = 0;
    cPlayer* pitcher = scene->GetPlayer(kSlotPitcher);
    if (pitcher && pitcher->cPlayerPitcher::mRole <= 18 && limit > 1 && last >= 0) {
        COORD2 location = GetLocation(last);
        int pitch = GetPitch(last);
        for (unsigned int compared = 1; compared <= count; ++compared) {
            int i = last - compared;
            int side = mBackend->mGame.mState->GetBattingSide();
            if (GetSide(i) == side && GetPitcherID(i) == pitcherID)
                continue;
            if (i >= 0) {
                COORD2 other = GetLocation(i);
                if (GetPitch(i) == pitch) {
                    float distance = Length(Subtract(location, other));
                    const float near = 0.4f;
                    int sameLocation = distance <= near;
                    if (GetBatterID(i) == batterID) {
                        ++sameBatter;
                        if (sameLocation)
                            ++sameBatter;
                    } else {
                        ++others;
                    }
                    if (sameBatter + others > 9 || sameBatter + others >= (int)count)
                        break;
                }
            }
            if (compared >= limit)
                break;
        }
    }
    const float perSameBatter = 0.02f;
    const float perOther = 0.01f;
    mPitchRepetition = 1.0f + sameBatter * perSameBatter + others * perOther;
    mPitchRepetition = CLAMP(mPitchRepetition, 1.0f, 1.2f);
    if (scene->GetControllerSlot(scene->GetPitchingSide()) == -1)
        mPitchRepetition = 1.0f;
}

// How much the pitcher has been repeating the same pitch, from 0 to 1.
float cPitchLog::GetPitchRepetition() const
{
    float share = (mPitchRepetition - 1.0f) / (1.2f - 1.0f);
    return share;
}

// The same from 1.0 to 1.2, which the batter's power and contact are multiplied by.
float cPitchLog::GetPitchRepetitionFactor() const
{
    return mPitchRepetition;
}

// A batter's plate appearance by its number, the first being 0, or 0 when there is none.
cAtBat* cPitchLog::GetAtBat(int side, int number, int batterID)
{
    return mAtBats.GetAtBat(side, batterID, number);
}

// Uses the last stored index for the -1 sentinel or a request above it.
int cPitchLog::ResolveIndex(int index) const
{
    if (index == -1 || index > mLastIndex)
        index = mLastIndex;
    return index;
}

// The club that threw a pitch.
int cPitchLog::GetSide(int index) const
{
    if (mPitches[ResolveIndex(index)].mSide)
        return 0;
    return 1;
}

// The batter a pitch was thrown to.
int cPitchLog::GetBatterID(int index) const
{
    return mPitches[ResolveIndex(index)].mBatterID;
}

// The pitcher who threw a pitch.
int cPitchLog::GetPitcherID(int index) const
{
    return mPitches[ResolveIndex(index)].mPitcherID;
}

// What a pitch came to.
unsigned int cPitchLog::GetResult(int index) const
{
    return mPitches[ResolveIndex(index)].mResult;
}

// Which kind of pitch it was.
unsigned int cPitchLog::GetPitch(int index) const
{
    return mPitches[ResolveIndex(index)].mPitch;
}

// Where a pitch crossed the plate.
COORD2 cPitchLog::GetLocation(int index) const
{
    return mPitches[ResolveIndex(index)].mLocation;
}

// A batter comes to the plate.
void cPitchLog::OnNewBatter(int batterID)
{
    cTPScene* scene = GetGameScene();
    if (scene) {
        mAtBats.StartAtBat(scene->mBackend->mGame.mState->GetBattingSide(), batterID, GetCount());
    }
}

// The next pitch goes in the history once its result is known.
void cPitchLog::OnEndOfPlay()
{
    mPitchPending = 1;
}

// Whether a pitch crossed the plate outside the strike zone.
int cPitchHistory::IsOutsideZone(const COORD2& location) const
{
    return abs(location.x) > 1.0f || abs(location.y) > 1.0f;
}

// The result of a pitch is known: adds it to the history, once. A pitch put in play is added with
// the result of the play instead.
void cPitchLog::OnPitchDone()
{
    if (GetGameScene() && mPitchPending && GetCount() && !mSkipPitch) {
        if (GetResult(-1) == PITCH_STRIKE
            && GetScene()->mUnk700->mUnk3A4->mOffer.CountsAsSwing())
            SetPitchResult(PITCH_STRIKESWING);
        if (GetResult(-1) != PITCH_CONTACT_FAIR) {
            int side = mBackend->mGame.mState->mState.GetFieldingSide();
            int result = GetResult(-1);
            int pitch = GetPitch(-1);
            COORD2 location = GetLocation(-1);
            mHistory.AddPitchResult(side, pitch, result, location);
            mPitchPending = 0;
        }
    }
}

// Empties the log for a new game.
void cPitchLog::Clear()
{
    for (int i = 0; i < MAX_PITCHES; ++i)
        mPitches[i].Clear();
    mAtBats.Clear();
    mCount = 0;
    mLastIndex = 0;
    mPitchPending = 1;
    mPitchRepetition = 1.0f;
    mAtBats.Clear();
}

// Which count the result of a pitch adds to.
int cPitchHistory::GetPitchResultCount(int result) const
{
    int count = COUNT_STRIKES;
    switch (result) {
    case PITCH_STRIKE:
    case PITCH_STRIKESWING:
        count = COUNT_STRIKES;
        break;
    case PITCH_BALL:
        count = COUNT_BALLS;
        break;
    case PITCH_UNINITIALIZED:
    case PITCH_CONTACT_FOUL:
        count = COUNT_OTHER;
        break;
    }
    return count;
}

// Which count the result of a play adds to. bases gets the bases of a hit.
int cPitchHistory::GetPlayResultCount(int result, int* bases) const
{
    if (result > PLAY_FOUL_OUT) {
        *bases = result - PLAY_FOUL_OUT;
        return COUNT_BASES;
    }
    return COUNT_OUTS;
}

// Starts with no pitches.
cPitchHistory::cPitchHistory()
{
    memset(mEntries, 0, sizeof(mEntries));
    for (int side = 0; side < NUM_SIDES; ++side) {
        for (int pitch = 0; pitch < NUM_PITCHES; ++pitch) {
            mPitchCounts[side][pitch] = 0;
            for (int zone = 0; zone < 2; ++zone)
                mEntries[side][pitch][zone].Clear();
        }
    }
}

// How well a kind of pitch has worked for a club: the part of its takes and misses that were
// strikes, and the part of the plays off it that were outs, which counts three times as much.
// baseScore stands in for a part with too few pitches.
float cPitchHistory::GetScore(int side, int pitch, float* strikes, float* outs,
                              float baseScore) const
{
    *strikes = -9.99f;
    *outs = -9.99f;
    int strikeCount = 0;
    int ballCount = 0;
    int baseCount = 0;
    int outCount = 0;
    for (int zone = 0; zone < 2; ++zone) {
        strikeCount += mEntries[side][pitch][zone].mCounts[COUNT_STRIKES];
        ballCount += mEntries[side][pitch][zone].mCounts[COUNT_BALLS];
        baseCount += mEntries[side][pitch][zone].mCounts[COUNT_BASES];
        outCount += mEntries[side][pitch][zone].mCounts[COUNT_OUTS];
    }
    int hasStrikes = 0;
    int hasOuts = 0;
    const float outWeight = 3.0f;
    const float strikeWeight = 1.0f;
    if (strikeCount + ballCount > 4) {
        *strikes = (float)strikeCount / (float)(strikeCount + ballCount);
        hasStrikes = 1;
    }
    if (baseCount + outCount > 1) {
        *outs = (float)outCount / (float)(baseCount + outCount);
        hasOuts = 1;
    }
    float score = 0.0f;
    float strikeScore = *strikes;
    float outScore = *outs;
    if (!hasStrikes)
        strikeScore = baseScore;
    if (!hasOuts)
        outScore = baseScore;
    score = (strikeScore * strikeWeight + outScore * outWeight) / (strikeWeight + outWeight);
    return score;
}

// Adds a pitch that was not put in play.
void cPitchHistory::AddPitchResult(int side, int pitch, int result, COORD2 location)
{
    int zone = IsOutsideZone(location);
    int count = GetPitchResultCount(result);
    mEntries[side][pitch][zone].Add(count);
    ++mPitchCounts[side][pitch];
}

// Adds a pitch that ended the plate appearance. A hit counts its bases.
void cPitchHistory::AddPlayResult(int side, int pitch, int result, COORD2 location)
{
    int zone = IsOutsideZone(location);
    int bases = 0;
    int count = GetPlayResultCount(result, &bases);
    mEntries[side][pitch][zone].Add(count, bases);
    ++mPitchCounts[side][pitch];
}

// The scene of the game being played, or 0.
cTPScene* cPitchLog::GetScene() const
{
    return GetGameScene();
}

// The pitches in the log.
inline int cPitchLog::GetCount() const
{
    return mCount;
}

// The index of the last pitch in the log.
inline int cPitchLog::GetLastIndex() const
{
    return mCount - 1;
}

// Notes what the plate appearance came to, and adds its last pitch to the history with that.
inline void cPitchLog::SetPlayResult(int result)
{
    if (GetGameScene()) {
        mAtBats.SetResult(result);
        int side = mBackend->mGame.mState->mState.GetFieldingSide();
        int pitch = 0;
        COORD2 location = MakeCoord2(0.0f, 0.0f);
        if (mCount) {
            pitch = GetPitch(-1);
            location = GetLocation(-1);
        }
        mHistory.AddPlayResult(side, pitch, result, location);
    }
}

// Notes what the last pitch came to.
inline void cPitchLog::SetPitchResult(int result)
{
    if (GetGameScene())
        mPitches[mLastIndex].mResult = result;
}

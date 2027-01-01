// runassignment.cpp: the runners' commands and what is kept beside them for each runner.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runassignment.cpp" (the __FILE__
// cRunnerCommands::Clear passes). Built inside runner_all.cpp (the runner folder is one unit). Its
// place there (the object's inner edges are open): from cRunnerCommand::CanKeep at 0x8026A75C, after
// runnerinput, to the object's static initializer. The path string, at 0x805DB764, follows the
// constants of CanKeep.
#line 1 "/mvp2004/source/common/ai/runner/runassignment.cpp"
// Whether a runner carrying out this command can go on with it when next is ordered: the same order
// again, or one that would turn them around too late to matter.
bool cRunnerCommand::CanKeep(cRunnerCommand* next) {
    cPlayer* runner = next->mRunner;
    if (mState == RUNASSIGNMENT_ADVANCE && next->mState == RUNASSIGNMENT_RETREAT &&
        IsAnimationCode9Or11(runner, 0)) {
        float distance;
        int base = runner->GetNearestBase(&distance);
        if (distance < 1296.0f && mBase > base && next->mBase < base)
            return true;
    }
    if (mArrival == 6 && mArrival != next->mArrival)
        return false;
    if (mArrival == 2 && next->mArrival == 3)
        return false;
    if (mState == RUNASSIGNMENT_FLYBALL && next->mState == RUNASSIGNMENT_FLYBALL) {
        float change = Abs(mMargin - next->mMargin);
        if (change > 0.25f)
            return false;
    }
    if (mState == next->mState && mBase == next->mBase && mUnk08 == next->mUnk08)
        return true;
    if (mState == RUNASSIGNMENT_ADVANCE && next->mState == RUNASSIGNMENT_RETREAT &&
        IsAnimationCode15(runner, 0)) {
        if (runner->mTargetBase == next->mBase && IsAnimationCode15(runner, 0) &&
            DistanceSquaredToBase(runner, 0) > 2304.0f)
            return false;
        return true;
    }
    if (mArrival == 2 && next->mArrival == 2 && mBase != next->mBase) {
        if (next->mBase < mBase && runner->mTagUpBase != -1)
            return false;
        return true;
    }
    if (mState == RUNASSIGNMENT_ADVANCE &&
        (next->mState == RUNASSIGNMENT_STATIONARY || next->mState == RUNASSIGNMENT_RETREAT) &&
        (IsAnimationCode15(runner, 0) ||
         (IsAnimationCode14(runner, 0) && runner->mTargetBase == next->mBase)))
        return true;
    if (mUnk0 == 8 && mState == RUNASSIGNMENT_LEADOFFINITIAL && next->mState == RUNASSIGNMENT_NONE)
        return true;
    if (runner && runner->mInt3C == next->mBase && next->mState == RUNASSIGNMENT_RETREAT &&
        mBase == runner->mInt3C)
        return true;
    return false;
}

// Saves the new command state. The diagnostic source location has no retail side effects.
void cRunnerCommand::SetState(int state, const char*, int) {
    mState = state;
}

// Which record is the runner's in slot.
inline int cRunAssignments::GetIndex(int slot) {
    return slot - 9;
}

// The lead of runner i in steps as the play began.
inline int cRunAssignments::GetStartLeadSteps(int i) {
    return mRunners[i].mStartLeadSteps;
}

// The lead of runner i in steps.
inline int cRunAssignments::GetLeadSteps(int i) {
    return mRunners[i].mLeadSteps;
}

// No base chosen for any runner.
inline void cRunnerBaseCache::Clear() {
    for (int i = 0; i < 4; ++i) {
        mBase[i] = -1;
        mUserStops[i] = 0;
    }
}

// The base chosen for a runner, or -1.
inline int cRunnerBaseCache::GetBase(cPlayer* runner) {
    return GetBase(runner->mSlot);
}

inline int cRunnerBaseCache::GetBase(int slot) {
    return mBase[slot - 9];
}

inline void cRunnerBaseCache::SetBase(cPlayer* runner, int base) {
    SetBase(runner->mSlot, base);
}

inline void cRunnerBaseCache::SetUserStop(int slot, int value) {
    mUserStops[slot - 9] = value;
}

inline int cRunnerBaseCache::GetUserStop(int slot) {
    return mUserStops[slot - 9];
}

// Chooses a base for the runner in slot. Pulling the runners behind back to it is switched off.
inline void cRunnerBaseCache::SetBase(int slot, int base) {
    int runner = slot - 9;
    int hold = 0;
    mUserStops[runner] = hold;
    mBase[runner] = base;
    for (int i = 0; i < runner; ++i) {
        if (mBase[i] > mBase[runner] && hold)
            mBase[i] = mBase[runner];
    }
}

// Empties the command of the runner in slot.
inline void cRunnerCommands::Clear(int slot) {
    Get(slot)->Clear(0, __FILE__, __LINE__);
}

// Takes over each wanted command that is not much the same as the one the runner is carrying out,
// unless the runner may not change yet.
inline void cRunnerCommands::Accept(cRunnerCommands* wanted) {
    for (int i = 0; i < mOwner->mRunnerCount; ++i) {
        cPlayer* runner = mOwner->mRunners[i];
        int slot = runner->mSlot;
        cRunnerCommand* current = Get(slot);
        cRunnerCommand* next = wanted->Get(slot);
        if (runner->mFloat48 <= mOwner->mScene->GetFrameTime() && !current->CanKeep(next)) {
            *current = *next;
            current->mAction = 0;
        }
    }
}

// The command of the runner in slot, or 0 when slot is not a runner's.
inline cRunnerCommand* cRunnerCommands::Get(int slot) {
    if (slot >= 9 && slot <= 12)
        return &mRecords[slot - 9];
    return 0;
}

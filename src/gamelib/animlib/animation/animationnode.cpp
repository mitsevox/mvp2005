// The nodes that play the animation graph for a part of a body.
#include "gamelib/animlib/animgraph.h"
#include "gamelib/animlib/warpslots.h"

int gKeepHipsPlace = 0;
bool gFrameNumberOnPreview = false;
const char* gStateGraphListName = "stategraph";
int gReleasingAlternateBank = 0;
COORD3 gHipsPlace = gZeroCoord3;
int gStateGraphListNameHash = HashString(gStateGraphListName, 0);

// Starts empty, for the body of one player.
cAnimationNode::cAnimationNode(cWarpObject* pose, int bodyPart, cTPScene* scene,
                               cChooseContext* context)
    : mPose(pose), mBodyPart(bodyPart), mScene(scene), mContext(context)
{
    mActive = 0;
    mPosing = 0;
    Reset();
}

// Stops playing and forgets the state.
void cAnimationNode::Reset()
{
    mState = 0;
    mKindId = 0;
    mUnk83C = 0;
    mLockedState = 0;
    mStateConnection = 0;
    mConnection = 0;
    mTransitionDue = 0;
    mTransition = 0;
    SetActive(0);
    mSlot = 0;
    mEventIndex = -1;
    mBlend.Clear();
    mBlend.mElapsed = 0.0f;
    mPlaybackIndex = -1;
    ClearSlots();
    mHeading = 0.0f;
    mSlotAge = -1;
    mPlaybacks.mCount = 0;
    mSavedPlaybacks.mCount = 0;
    mUnk85C = 0;
}

// The pose goes back to the bare skeleton when the node starts to play, and lets go of its
// animations when it stops.
void cAnimationNode::SetActive(int active)
{
    if (active && !mActive) {
        if (!mBodyPart)
            mPose->ResetPose();
    } else if (!mBodyPart && !active) {
        mPose->Begin(0);
        mPose->Finish(0);
    }
    mActive = active;
}

// Clears the pose's second set of animations when the posing stops.
void cAnimationNode::SetPosing(int posing)
{
    if (posing && !mPosing && !mBodyPart) {
        // Nothing is left here: the start of the posing needs no work.
    } else if (!mBodyPart && !posing && mPosing) {
        mPose->Begin(cWarpObject::kAlternateBank);
        mPose->Finish(cWarpObject::kAlternateBank);
    }
    mPosing = posing;
}

// Lets go of every animation the pose uses, in both of its sets.
void cAnimationNode::ReleaseAnimations()
{
    mPose->Begin(0);
    mPose->Finish(0);
    gReleasingAlternateBank = 1;
    mPose->Begin(cWarpObject::kAlternateBank);
    mPose->Finish(cWarpObject::kAlternateBank);
    gReleasingAlternateBank = 0;
}

// An empty slot plays nothing, so it does not bend anything either.
void cAnimationNode::Slot::SetInUse(int inUse)
{
    mInUse = inUse;
    if (!inUse) {
        mChoice.mFit.mHasOffset = 0;
        mChoice.mFit.mHasRate = 0;
        mChoice.mFit.mHasTurn = 0;
    }
}

// The two shares make 1. When the blend is over, the slot blended from is free again. Before the
// blend starts, the share it starts from is stored, but the interpolated one replaces it at once.
void cAnimationNode::UpdateBlend(float* weights)
{
    float weight;
    float fraction;
    if (mBlend.mDuration != 0.0f)
        fraction = mBlend.mElapsed / mBlend.mDuration;
    else
        fraction = 1.0f;
    if (fraction <= 0.0f)
        weight = mBlend.mFrom;
    if (fraction >= 1.0f)
        weight = mBlend.mTo;
    else
        weight = gCurveInterpolator->Interpolate(mBlend.mFrom, mBlend.mTo, mBlend.mFromSlope,
                                           mBlend.mToSlope, fraction);
    weights[1] = weight;
    weights[0] = 1.0f - weight;
    if (weights[0] == 0.0f || fraction == 1.0f)
        mSlots[(mSlot + 2) % 3].SetInUse(0);
}

// Works out where a node of the skeleton will be when the current animation has played for a time
// (in seconds, at this many frames a second). With an event the time counts from the event's
// start and stops at its end. Returns 0 if the animation has no such event.
int cAnimationNode::GetNodeAtTime(int node, unsigned int event, COORD3* position, MATRIX3* rotation,
                                  float time, float rate)
{
    cWarpPlayback playbacks[cPlaybackList::kCapacity];
    Slot* slot = &mSlots[mSlot];
    cChoice choice = slot->mChoice;
    if (slot->mChooser->UpdateChoice(&choice, mContext))
        slot->mChoice = choice;
    int count = slot->mChoice.mAssetCount;
    if (count) {
        float fraction = 0.0f;
        for (int i = 0; i < count; ++i) {
            cAnimation* animation = slot->mChoice.mAssets[i]->GetAsset()->GetAnimation();
            cWarpPlayback* playback = &playbacks[i];
            playback->mAbsTrans = slot->mAbsTrans;
            playback->mStarted = slot->mStarted;
            playback->mMoveWeight = 0.0f;
            playback->mPathHeading = slot->mPathHeading;
            playback->mHeading = mHeading;
            playback->mAnimName = animation->GetAnimName();
            playback->mInfo = animation->GetAnimInfo();
            if (i == 0) {
                float lastFrame = (float)animation->GetFrameCount() - 1.0f;
                if (event) {
                    cAnimationEventList& events = playback->mInfo->GetEvents();
                    int index = events.FindEventType(event);
                    if (index == -1)
                        return 0;
                    float start = events.GetEventTime(index) / rate;
                    float end = start + events.GetEventDuration(index) / rate;
                    float played = time * playback->mInfo->GetDataRate();
                    float reached = start + played;
                    if (reached > end)
                        reached = end;
                    if (reached < start)
                        reached = start;
                    fraction = reached * rate / lastFrame;
                } else {
                    fraction = slot->mTime +
                               time * playback->mInfo->GetDataRate() * rate / lastFrame;
                }
            }
            playback->mFraction = fraction > 1.0f ? 1.0f : fraction < 0.0f ? 0.0f : fraction;
            playback->mLastFraction = slot->mTime;
            playback->mWeight = slot->mChoice.mWeights[i];
        }
    }
    // The warps are gone through here and after the pose, but nothing is done with them.
    for (int i = 0; i < Slot::kWarpCount; ++i) {
    }
    if (!gKeepHipsPlace)
        mPose->Pose(playbacks, count, cWarpObject::kWithHands | cWarpObject::kInPlace,
                    cWarpObject::kBody);
    else
        mPose->Pose(playbacks, count, cWarpObject::kWithHands, cWarpObject::kBody);
    for (int i = 0; i < Slot::kWarpCount; ++i) {
    }
    return ((cPoseNode*)mContext->GetAuxiliaryAnimationNode())
        ->GetNode(node, position, rotation, 0);
}

// The player's debug page shows these: weight, name, time and frame rate.
int cAnimationNode::ListPlaybacks(char** lines, int capacity)
{
    int i;
    for (i = 0; i < mSavedPlaybacks.mCount && i < capacity; ++i) {
        bool flip = mSavedPlaybacks.mEntries[i].mInfo->IsMirrored() || mContext->IsFlipped();
        sprintf(lines[i], "%d%%%%%s - %x(%#5.1f) r:%.1f",
                (int)(mSavedPlaybacks.mEntries[i].mWeight * 100.0f), flip ? "(flip)" : "",
                mSavedPlaybacks.mEntries[i].mAnimName,
                mSavedPlaybacks.mEntries[i].mFraction * 100.0f,
                mSavedPlaybacks.mEntries[i].mInfo->GetDataRate());
    }
    return i;
}

// Plays the next frame: picks what each of the two newest slots plays, moves the animations on,
// makes the pose from them and tells the player about the events they reached. The warps then
// change the speed or the finished pose. flags has 2 set when the whole pose is needed at once.
void cAnimationNode::Update(int flags)
{
    int transitioned = 0;
    int hasWarps = 0;
    if (!mBodyPart)
        mPose->Begin(flags);
    if (!mActive) {
        if (mBodyPart || !mKindId)
            return;
        SetActive(1);
    }

    mBlend.mElapsed += gFrameStep * (1.0f / 60.0f);
    if (mTransitionDue) {
        cTransition* transition = mTransition;
        mTransition = 0;
        mTransitionDue = 0;
        transitioned = 1;
        StartTransition(transition);
    }

    mPlaybacks.mCount = 0;
    int found[kFoundCapacity];
    int foundCount = 0;
    cAnimInfo* info = 0;
    float weights[2];
    int playbackIndices[2];
    UpdateBlend(weights);

    int first = (mSlot + 2) % 3;
    int slot;
    int i;
    int j;
    for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
        SetSlotAge(slot);
        playbackIndices[i] = -1;
        if (mSlots[slot].GetInUse()) {
            cChoice choice;
            int changed;
            if (transitioned && slot == mSlot)
                changed = mSlots[slot].mChooser->ChooseAgain(&choice, mContext);
            else
                changed = mSlots[slot].mChooser->UpdateChoice(&choice, mContext);
            if (changed)
                mSlots[slot].mChoice = choice;
            int assetCount = mSlots[slot].mChoice.mAssetCount;
            if (!mBodyPart) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp && mSlots[slot].mChoice.mAssetCount > 0)
                        warp->Begin(&mSlots[slot].mChoice, mContext);
                    ++j;
                } while (warp && j < Slot::kWarpCount);
                hasWarps = hasWarps || j > 1;
            }
            for (j = 0; j < assetCount; ++j) {
                cAnimAsset* asset = mSlots[slot].mChoice.mAssets[j]->GetAsset();
                cWarpPlayback* playback = &mPlaybacks.mEntries[mPlaybacks.mCount];
                playback->mAbsTrans = mSlots[slot].mAbsTrans;
                playback->mStarted = mSlots[slot].mStarted;
                playback->mPathHeading = mSlots[slot].mPathHeading;
                playback->mFit = mSlots[slot].mChoice.mFit;
                playback->mHeading = mHeading;
                playback->mFraction = mSlots[slot].mTime;
                playback->mFrameTime = gFrameStep * (1.0f / 60.0f);
                playback->mWeight = mSlots[slot].mChoice.mWeights[j] * weights[i];
                if (playback->mFit.mHasRate && playback->mFraction >= playback->mFit.mRateStart &&
                    playback->mFraction < playback->mFit.mRateEnd)
                    playback->mFrameTime *= playback->mFit.mRate;
                int added = asset->Describe(playback, cPlaybackList::kCapacity - mPlaybacks.mCount);
                if (j == 0)
                    playbackIndices[i] = mPlaybacks.mCount;
                if (slot == mSlot) {
                    if (j == 0) {
                        mPlaybackIndex = mPlaybacks.mCount;
                        if (mLockedState == mKindId)
                            mLockedState = 0;
                        info = playback->mInfo;
                    }
                    playback->mMoveWeight = mSlots[slot].mChoice.mWeights[j];
                } else {
                    playback->mMoveWeight = 0.0f;
                }
                mPlaybacks.mCount += added;
            }
        }
    }
    SetSlotAge(-1);

    mPose->Advance(mPlaybacks.mEntries, mPlaybacks.mCount, flags);

    if (hasWarps && !mBodyPart) {
        for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
            SetSlotAge(slot);
            if (playbackIndices[i] != -1) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp) {
                        int index = playbackIndices[i];
                        if (mSlots[slot].mChoice.mAssetCount > 0)
                            warp->AdjustTime(&mPlaybacks.mEntries[index], &mSlots[slot].mChoice,
                                             mContext);
                    }
                    ++j;
                } while (warp && j < Slot::kWarpCount);
            }
        }
        SetSlotAge(-1);
    }

    int needsPlace = UpdateEvents(mPlaybacks.mEntries, mPlaybacks.mCount, &mEventIndex, found,
                                  kFoundCapacity, &foundCount);
    if (!mBodyPart) {
        bool showPose = needsPlace || (flags & cWarpObject::kWithHands);
        int poseFlags = cWarpObject::kMoving;
        if (showPose) {
            poseFlags |= cWarpObject::kWithHands;
            mUnk85C = 1;
        }
        mPose->Pose(mPlaybacks.mEntries, mPlaybacks.mCount, poseFlags, cWarpObject::kBody);
    }
    if (foundCount && info)
        info->GetEvents().DispatchEvents(mPose, found, foundCount, mPose, this);

    if (hasWarps && !mBodyPart) {
        for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
            SetSlotAge(slot);
            if (playbackIndices[i] != -1) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp) {
                        int index = playbackIndices[i];
                        if (mSlots[slot].mChoice.mAssetCount > 0)
                            warp->Apply(&mPlaybacks.mEntries[index], &mSlots[slot].mChoice,
                                        mContext, mPose);
                    }
                    ++j;
                } while (warp && j < Slot::kWarpCount);
            }
        }
        SetSlotAge(-1);
    }

    for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
        if (playbackIndices[i] != -1) {
            mSlots[slot].mTime = mPlaybacks.mEntries[playbackIndices[i]].mFraction;
            mSlots[slot].mStarted = mPlaybacks.mEntries[playbackIndices[i]].mStarted;
            mSlots[slot].mPathHeading = mPlaybacks.mEntries[playbackIndices[i]].mPathHeading;
            mHeading = mPlaybacks.mEntries[playbackIndices[i]].mHeading;
        }
    }
    if (transitioned && mUnk83C && mUnk83C != mKindId)
        GoToState(0);
}

// The pose lets go of the animations that were not used.
void cAnimationNode::FinishPose(int flags)
{
    mPose->Finish(flags);
}

// Shows what LoadPlaybacks read back. A second body only does so while the context asks for it.
void cAnimationNode::ShowSavedPose()
{
    if (!mBodyPart)
        mPose->Begin(cWarpObject::kAlternateBank);
    if (!mBodyPart || !mContext->GetBestDetailLevel() ||
        (mContext->IsUnk71CPositive() && mBodyPart == cWarpObject::kFace))
        mPose->Pose(mSavedPlaybacks.mEntries, mSavedPlaybacks.mCount,
                    cWarpObject::kAlternateBank | cWarpObject::kWithHands, mBodyPart);
}

// Words and half words of a stream that a caller keeps the position in.
inline void WriteWord(unsigned int** stream, unsigned int value)
{
    *(*stream)++ = value;
}

inline void WriteHalf(unsigned int** stream, unsigned short value)
{
    *(*(unsigned short**)stream)++ = value;
}

// Fractions and weights take 16 bits each. The pointer's lowest bit holds mAbsTrans.
void cAnimationNode::SavePlaybacks(unsigned int** stream)
{
    unsigned int* out = *stream;
    unsigned int** cursor = &out;
    const float angleScale = 10430.06f;
    int count = mPlaybacks.mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        float fraction = playback->mFraction;
        unsigned int info = (unsigned int)playback->mInfo;
        info |= playback->mAbsTrans;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        float weight = playback->mWeight;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        int angles = 0;
        if (!mBodyPart) {
            short heading = (short)(AngleBetween(playback->mHeading, 0.0f) * angleScale);
            short turned = (short)(AngleBetween(playback->mPathHeading, 0.0f) * angleScale);
            angles = (unsigned short)heading | (turned << 16);
        }
        WriteWord(cursor, playback->mAnimName);
        WriteWord(cursor, info);
        WriteHalf(cursor, (int)(fraction * 65535.0f));
        WriteHalf(cursor, (int)(weight * 65535.0f));
        if (!mBodyPart)
            WriteWord(cursor, angles);
    }
    *stream = out;
}

// Reads what SavePlaybacks wrote. The list tells how many there are.
void cAnimationNode::LoadPlaybacks(const unsigned int** stream, cPlaybackList* list)
{
    int count = list->mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const float fractionScale = 1.0f / 65535.0f;
    const float angleScale = 1.0f / 10430.06f;
    cWarpPlayback* playback = list->mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        unsigned int animName = *(*stream)++;
        unsigned int info = *(*stream)++;
        unsigned int packed = *(*(const unsigned short**)stream)++;
        float fraction = packed * fractionScale;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        packed = *(*(const unsigned short**)stream)++;
        float weight = packed * fractionScale;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        short heading = 0;
        short turned = 0;
        if (!mBodyPart) {
            int angles = *(*stream)++;
            heading = angles;
            turned = angles >> 16;
        }
        playback->mAnimName = animName;
        playback->mAbsTrans = info & 1;
        playback->mInfo = (cAnimInfo*)(info & ~1);
        playback->mFraction = fraction;
        playback->mWeight = weight;
        if (!mBodyPart) {
            playback->mHeading = heading * angleScale;
            playback->mPathHeading = turned * angleScale;
        }
        playback->mStarted = 1;
        playback->mLastFraction = playback->mFraction;
        playback->mMoveWeight = 0.0f;
        playback->mFrameTime = 0.0f;
    }
}

// Reads two recorded frames and makes one between them. An animation in both is played at a
// fraction between the two; one that is only in the second is added with its share. Animations
// with next to no share are left out.
void cAnimationNode::BlendPlaybacks(int fromCount, int toCount, const unsigned int** from,
                                    const unsigned int** to, float weight)
{
    const unsigned int* fromStream = *from;
    const unsigned int* toStream = *to;
    const unsigned int** fromCursor = &fromStream;
    const unsigned int** toCursor = &toStream;
    static cPlaybackList fromList;
    static cPlaybackList toList;
    fromList.mCount = fromCount;
    toList.mCount = toCount;
    LoadPlaybacks(fromCursor, &fromList);
    LoadPlaybacks(toCursor, &toList);

    cWarpPlayback* entry = mSavedPlaybacks.mEntries;
    cWarpPlayback* added = toList.mEntries;
    int count = fromCount;
    const float smallest = 0.001f;
    float toShare = weight;
    float fromShare = 1.0f - toShare;
    int used[cPlaybackList::kCapacity];
    int j;
    mSavedPlaybacks = fromList;
    if (fromCount && toCount) {
        for (j = 0; j < fromCount; ++entry, ++j) {
            entry->mWeight *= fromShare;
            used[j] = 0;
        }
        for (j = 0; j < toCount; ++j, ++added)
            added->mWeight *= toShare;
    }

    cWarpPlayback* end = &mSavedPlaybacks.mEntries[fromCount];
    added = toList.mEntries;
    for (int i = 0; i < toCount; ++i, ++added) {
        unsigned int name = added->mAnimName;
        float share = added->mWeight;
        float fraction = added->mFraction;
        float heading = added->mHeading;
        float turned = added->mPathHeading;
        int found = 0;
        entry = mSavedPlaybacks.mEntries;
        if (toCount >= fromCount) {
            for (j = 0; j < fromCount; ++entry, ++j) {
                if (!used[j] && name == entry->mAnimName) {
                    used[j] = 1;
                    found = 1;
                    break;
                }
            }
        } else {
            int candidates[cPlaybackList::kCapacity];
            int candidateCount = 0;
            for (j = 0; j < fromCount; ++entry, ++j) {
                if (!used[j] && name == entry->mAnimName)
                    candidates[candidateCount++] = j;
            }
            if (candidateCount > 0) {
                for (j = 0; j < candidateCount; ++j) {
                    cWarpPlayback* candidate = &mSavedPlaybacks.mEntries[candidates[j]];
                    if (fraction > candidate->mFraction) {
                        used[candidates[j]] = 1;
                        entry = candidate;
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    used[candidates[0]] = 1;
                    found = 1;
                    entry = &mSavedPlaybacks.mEntries[candidates[0]];
                }
            }
        }
        if (found) {
            float entryShare = entry->mWeight;
            float entryFraction = entry->mFraction;
            float entryHeading = entry->mHeading;
            float entryTurned = entry->mPathHeading;
            float bothShares = entryShare + share;
            entry->mWeight = bothShares;
            if (fraction >= entryFraction) {
                entry->mFraction = entryFraction + (fraction - entryFraction) * toShare;
            } else {
                fraction += 1.0f;
                float blended = entryFraction + (fraction - entryFraction) * toShare;
                if (blended > 1.0f)
                    blended -= 1.0f;
                entry->mFraction = blended;
            }
            entry->mHeading = entryHeading + AngleBetween(heading, entryHeading) * toShare;
            entry->mPathHeading = entryTurned + AngleBetween(turned, entryTurned) * toShare;
        } else if (share > smallest && count < cPlaybackList::kCapacity) {
            *end = *added;
            ++end;
            ++count;
        }
    }

    entry = mSavedPlaybacks.mEntries;
    cWarpPlayback* last = &entry[count - 1];
    for (j = 0; j < count; ++j, ++entry) {
        if (entry->mWeight < 0.001f) {
            --count;
            if (j < count) {
                *entry = *last;
                --last;
            }
        }
    }
    mSavedPlaybacks.mCount = count;
    *from = fromStream;
    *to = toStream;
}

// None of the three plays any longer.
void cAnimationNode::ClearSlots()
{
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(0);
}

// The slot before the current one, around the ring of three.
unsigned int cAnimationNode::GetPreviousAnimationKind()
{
    unsigned int kind = 0;
    if (mSlots[(mSlot + 2) % 3].GetInUse())
        kind = mSlots[(mSlot + 2) % 3].mKindId;
    return kind;
}

// Asks the state's chooser for an animation and copies the state's settings beside it.
int cAnimationNode::LoadSlot(unsigned int state, Slot* slot, cChooseContext* context, int b, int c)
{
    SetSlotAge((mSlot + 1) % 3);
    cState* record = FindState(state);
    cChoice choice;
    slot->mChooser = (cChooser*)cTunablesList::Get()->FindValue(record->GetChooserListName());
    if (!slot->mChooser->Choose(&choice, context, b, c) || !choice.mAssetCount)
        return 0;
    slot->mKindId = state;
    slot->mTime = 0.0f;
    slot->SetInUse(0);
    slot->mChoice = choice;
    int warpCount = record->mWarpCount;
    slot->mWarpCount = warpCount;
    for (int i = 0; i < Slot::kWarpCount; ++i) {
        if (i < warpCount) {
            int warp = cTunablesList::Get()->FindValue(record->mWarpNames[i]);
            if (warp != -1)
                slot->mWarps[i] = (cAnimationWarp*)warp;
        } else {
            slot->mWarps[i] = 0;
        }
    }
    slot->mAbsTrans = record->mAbsTrans;
    slot->mStarted = 0;
    return 1;
}

// Loads the slot after the current one, for the player's own context.
int cAnimationNode::LoadNextSlot(unsigned int state)
{
    return LoadSlot(state, &mSlots[(mSlot + 1) % 3], mContext, 0, 0);
}

// Makes the slot after the current one the current one and works out where in its animation to
// start: some frames in, at one of its events, or as far as the previous animation has got.
void cAnimationNode::StartSlot(float offset, unsigned int state, int mode, unsigned int fromEvent,
                               unsigned int toEvent)
{
    if (!state)
        return;
    if (!mTransitionDue)
        mSlot = (mSlot + 1) % 3;
    mEventIndex = -1;
    Slot* slot = &mSlots[mSlot];
    cState* record = FindState(state);
    slot->SetInUse(1);
    mSlots[(mSlot + 1) % 3].SetInUse(0);
    slot->mTime = 0.0f;
    slot->mStarted = 0;
    if (fromEvent) {
        cChoice choice;
        if (slot->mChooser->ChooseForEvent(&choice, mContext, fromEvent))
            slot->mChoice = choice;
    }
    bool atEvent = toEvent && toEvent != gStartEvent;
    if (offset != 0.0f || atEvent || mode > cTransition::kDuringEvent) {
        if (slot->mChoice.mAssetCount > 0) {
            cAnimation* animation = slot->mChoice.mAssets[0]->GetAsset()->GetAnimation();
            if (animation) {
                float eventTime;
                float duration;
                float frames = animation->GetFrameCount();
                if (atEvent) {
                    cAnimationEventList& events = animation->GetAnimInfo()->GetEvents();
                    int index = events.FindEventType(toEvent);
                    if (index == -1)
                        offset = 0.0f;
                    else
                        offset += events.GetEventTime(index);
                    if (mode > cTransition::kDuringEvent) {
                        eventTime = events.GetEventTime(index);
                        duration = events.GetEventDuration(index);
                    }
                } else if (mode > cTransition::kDuringEvent) {
                    duration = frames;
                }
                if (mode > cTransition::kDuringEvent) {
                    float part;
                    if (fromEvent == gStartEvent) {
                        part = mSlots[(mSlot + 2) % 3].mTime;
                    } else {
                        cAnimation* previous = mSlots[(mSlot + 2) % 3]
                                                   .mChoice.mAssets[0]
                                                   ->GetAsset()
                                                   ->GetAnimation();
                        cAnimationEventList& events = previous->GetAnimInfo()->GetEvents();
                        int index = events.FindEventType(fromEvent);
                        float previousTime = events.GetEventTime(index);
                        float previousDuration = events.GetEventDuration(index);
                        if (previousDuration < 1.0f)
                            previousDuration = 1.0f;
                        part = (mSlots[(mSlot + 2) % 3].mTime * previous->GetFrameCount() -
                                previousTime) /
                               previousDuration;
                    }
                    if (mode == cTransition::kReverseProgress)
                        part = 1.0f - part;
                    offset += duration * part;
                }
                if (frames > 0.0f)
                    slot->mTime = offset / (frames - 1.0f);
            }
        }
    }
    mState = record;
    if (record)
        SetAnimationCode(record->mActionState);
    else
        SetAnimationCode(gDefaultActionState);
    mKindId = state;
    mPlaybackIndex = -1;
    mLockedState = 0;
    mConnection = 0;
    mStateConnection = 0;
    mTransition = 0;
}

// Keeps what StartState and GoToState change.
void cAnimationNode::Save(SavedState* saved)
{
    saved->mActive = mActive;
    saved->mStateConnection = mStateConnection;
    saved->mConnection = mConnection;
    saved->mTransition = mTransition;
    saved->mUnk83C = mUnk83C;
    saved->mTransitionDue = mTransitionDue;
    saved->mNextSlot = mSlots[(mSlot + 1) % 3];
    saved->mSlot = mSlot;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    const Slot* slot = mSlots;
    for (int i = 0; i < 3; ++i, ++slot)
        saved->mInUse[i] = slot->mInUse;
}

// Puts all of it back.
void cAnimationNode::Restore(const SavedState* saved)
{
    SetActive(saved->mActive);
    mStateConnection = saved->mStateConnection;
    mConnection = saved->mConnection;
    mTransition = saved->mTransition;
    mUnk83C = saved->mUnk83C;
    mTransitionDue = saved->mTransitionDue;
    mSlot = saved->mSlot;
    mSlots[(mSlot + 1) % 3] = saved->mNextSlot;
    mSlots[mSlot].mChoice.mFit.mHasOffset = saved->mHasOffset;
    mSlots[mSlot].mChoice.mFit.mHasRate = saved->mHasRate;
    mSlots[mSlot].mChoice.mFit.mHasTurn = saved->mHasTurn;
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(saved->mInUse[i]);
}

// When the new state has nothing to play, the old one goes on.
bool cAnimationNode::StartState(unsigned int state, float frames, int lock)
{
    bool started = true;
    if (state) {
        SavedState saved;
        Save(&saved);
        if (frames == 0.0f) {
            for (int i = 0; i < 3; ++i)
                mSlots[i].SetInUse(0);
        }
        SetActive(1);
        mStateConnection = 0;
        mConnection = 0;
        mUnk83C = 0;
        if (LoadNextSlot(state)) {
            StartSlot(0.0f, state, 0, 0, 0);
            mUnk83C = state;
            mLockedState = lock ? state : 0;
            mBlend.mFrom = 0.0f;
            mBlend.mTo = 1.0f;
            mBlend.mElapsed = 0.0f;
            if (frames != 0.0f) {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = frames * (1.0f / 60.0f);
            } else {
                mSlots[(mSlot + 2) % 3].SetInUse(0);
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = 0.0f;
            }
        } else {
            started = false;
            Restore(&saved);
        }
    } else {
        Reset();
    }
    return started;
}

// Goes through the events of an animation, its start and its end, for the first one between two
// moments (fractions of it) or after them that one of the connections has a transition for.
// Without one the first connection is taken. Returns how many frames after last it comes.
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                     float last, float fraction, cAnimationConnection** connection,
                     cTransition** transition)
{
    int i = 0;
    if (!count) {
        *connection = 0;
        *transition = 0;
        return 0.0f;
    }
    cAnimationConnection** candidates = (cAnimationConnection**)connections;
    cTransition* foundTransition = 0;
    cAnimationConnection* found = 0;
    float frames = -1.0f;
    float start = 0.0f;
    float end = 0.0f;
    float time = 0.0f;
    cAnimationEventList& events = info->GetEvents();
    int eventCount = events.GetCount();
    for (i = -1; !found && i <= eventCount; ++i) {
        unsigned int type;
        float timeEnd;
        if (frames < 0.0f) {
            frames = gAnimationProvider->QueryAnimationDuration(animName) - 1.0f;
            start = last * frames;
            end = fraction * frames;
        }
        if (i == -1) {
            type = gStartEvent;
            time = 0.0f;
            timeEnd = frames;
        } else if (i == eventCount) {
            type = gEndEvent;
            time = frames - 2.0f;
            timeEnd = time;
        } else {
            type = events.GetEventType(i);
            time = events.GetEventTime(i);
            timeEnd = time + events.GetEventDuration(i);
        }
        for (int j = 0; j < count && !found; ++j) {
            cTransition* option = candidates[j]->GetTransition(type);
            if (option) {
                if (time > end) {
                    foundTransition = option;
                    found = candidates[j];
                } else if (timeEnd >= start && option->GetBlendStart() > cTransition::kAtEvent) {
                    time = start;
                    foundTransition = option;
                    found = candidates[j];
                }
            }
        }
    }
    if (!found && count)
        found = candidates[0];
    if (connection)
        *connection = found;
    if (transition)
        *transition = foundTransition;
    time -= start;
    return time;
}

// The connection's transition for the start of an animation. Without one it is the transition of the
// last event between two moments (fractions of the animation) that has one with a blend start set.
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction)
{
    cTransition* transition = connection->GetTransition(gStartEvent);
    if ((!transition || transition->GetBlendStart() <= cTransition::kAtEvent) && info) {
        float frames = -1.0f;
        float start = 0.0f;
        float end = 0.0f;
        cAnimationEventList& events = info->GetEvents();
        int i = events.GetCount();
        while (!transition && i--) {
            transition = connection->GetTransition(events.GetEventType(i));
            if (!transition || transition->GetBlendStart() > cTransition::kAtEvent) {
                if (frames < 0.0f) {
                    frames = gAnimationProvider->QueryAnimationDuration(animName);
                    start = last * frames;
                    end = fraction * frames;
                }
                float time = events.GetEventTime(i);
                if (time < end) {
                    float timeEnd = time + events.GetEventDuration(i);
                    if (timeEnd < start)
                        transition = 0;
                } else {
                    transition = 0;
                }
            } else {
                transition = 0;
            }
        }
    }
    return transition;
}

// The connection from the current animation to the one in the next slot; without one of its own,
// the state's.
void cAnimationNode::FindSlotConnection()
{
    cAnimation* current = mSlots[mSlot].mChoice.mAssets[0]->GetAsset()->GetAnimation();
    cAnimAsset* next = mSlots[(mSlot + 1) % 3].mChoice.mAssets[0]->GetAsset();
    mConnection = current->FindConnection((unsigned int)next);
    if (!mConnection)
        mConnection = mStateConnection;
}

// Loads the state a second time and lets the next frame blend to it.
void cAnimationNode::RepeatState()
{
    mStateConnection = FindStateConnection(mState, mKindId);
    if (LoadNextSlot(mKindId)) {
        FindSlotConnection();
        if (mPlaybackIndex != -1) {
            const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
            mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                              playback.mLastFraction, playback.mFraction);
        }
        mTransitionDue = 1;
    }
}

// Loads the state the connection leads to, or finds the connection the state's animation reaches
// first. When there is nothing to play, everything stays as it was.
int cAnimationNode::GoToState(cAnimationConnection* connection)
{
    int loaded = 1;
    SavedState saved;
    Save(&saved);
    SetActive(1);
    mConnection = 0;
    if (connection) {
        mStateConnection = connection;
    } else {
        cTunables* connections[4];
        const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
        int count = mState->FindConnections(mUnk83C, connections, 4);
        if (playback.mLastFraction <= playback.mFraction) {
            FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                           playback.mLastFraction, playback.mFraction, &mStateConnection,
                           &mTransition);
        } else {
            if (playback.mLastFraction < 1.0f)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               playback.mLastFraction, 1.0f, &mStateConnection, &mTransition);
            if (!mTransition)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               0.0f, playback.mFraction, &mStateConnection, &mTransition);
        }
    }
    if (mStateConnection) {
        if (!LoadNextSlot(mStateConnection->GetDestination(mUnk83C, mContext))) {
            loaded = 0;
        } else {
            FindSlotConnection();
            if (!mTransitionDue && mConnection->HasBlendTransitions()) {
                const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
                mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                                  playback.mLastFraction, playback.mFraction);
                if (mTransition)
                    mTransitionDue = 1;
            }
        }
    } else {
        loaded = LoadNextSlot(mUnk83C);
        if (loaded && (mState->mSnapDefault || FindStateConnection(mState, mKindId)))
            mTransitionDue = 1;
    }
    if (!loaded)
        Restore(&saved);
    return loaded;
}

// Asks the state for one connection with that key. It counts only if it really leads there.
cAnimationConnection* cAnimationNode::FindStateConnection(cState* from, unsigned int to)
{
    if (!from)
        from = cState::Find(to);
    cAnimationConnection* connection;
    if (from->FindConnections(to, (cTunables**)&connection, 1) && connection &&
        connection->GetDestination(mUnk83C, mContext) == to)
        return connection;
    return 0;
}

// A state that cannot be reached leaves the one asked for before it.
bool cAnimationNode::SetState(unsigned int state, bool lock, unsigned int connection)
{
    if (state) {
        if (!mKindId || (mPlaybackIndex == -1 && !mLockedState))
            return StartState(state, 0.0f, 0);
        unsigned int previous = mUnk83C;
        if (previous != state) {
            if (!mLockedState || mLockedState == state) {
                mUnk83C = state;
                if (!GoToState(connection ? cConnection::Find(connection) : 0)) {
                    mUnk83C = previous;
                    return false;
                }
                mLockedState = lock ? state : 0;
            } else {
                return false;
            }
        }
    } else {
        Reset();
    }
    return true;
}

// Blends as the transition says; without one, over four frames.
void cAnimationNode::StartTransition(cTransition* transition)
{
    if (mUnk83C && mState) {
        float duration = 0.0f;
        int function = 0;
        float offset;
        int start;
        unsigned int state;
        if (mStateConnection) {
            state = mStateConnection->GetDestination(mUnk83C, mContext);
            LoadNextSlot(state);
        } else {
            state = mUnk83C;
        }
        if (transition) {
            transition->GetBlend(&duration, &offset, &start, &function);
            StartSlot(offset, state, start, transition->GetFromEvent(), transition->GetToEvent());
        } else {
            StartSlot(0.0f, state, 0, 0, 0);
        }
        mBlend.mFrom = 0.0f;
        mBlend.mTo = 1.0f;
        if (transition) {
            if (function == 1) {
                mBlend.mToSlope = 1.0f;
                mBlend.mFromSlope = 1.0f;
            } else {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
            }
            mBlend.mDuration = duration * (1.0f / 60.0f);
            mBlend.mElapsed = 0.0f;
        } else {
            mBlend.mFromSlope = 0.0f;
            mBlend.mDuration = 4.0f / 60.0f;
            mBlend.mToSlope = 0.0f;
            mBlend.mElapsed = 0.0f;
        }
    }
}

// The end of an animation starts the next state; other events do when the connection has a
// transition for them.
void cAnimationNode::HandleEvent(int event, void* payload, int value)
{
    if (mTransitionDue)
        return;
    if (event == gAnimationEndEvent) {
        mTransition = 0;
        if (mConnection && mConnection->HasTransitionNames())
            mTransition = mConnection->GetTransition(gEndEvent);
        if (mTransition || (mStateConnection && !value) || mKindId != mUnk83C) {
            mTransitionDue = 1;
        } else {
            cAnimationConnection* connection = FindStateConnection(mState, mKindId);
            if (connection) {
                GoToState(connection);
                mTransitionDue = 1;
                if (mConnection && mConnection->HasTransitionNames())
                    mTransition = mConnection->GetTransition(gEndEvent);
                else
                    mTransition = 0;
            }
        }
    } else {
        RaiseEvent(this, event, payload, value, 0);
        if (mConnection && mConnection->HasTransitionNames()) {
            mTransition = mConnection->GetTransition(((cTunables*)payload)->GetTypeId());
            if (mTransition)
                mTransitionDue = 1;
        }
    }
    if (mTransitionDue)
        mContext->OnAnimationEvent(event, (const float*)payload, value);
}

// The animations count by their share of the player's movement.
float cAnimationNode::GetTimeToEvent(unsigned int event, int ignoreRate)
{
    float lengths[kMovingCapacity];
    float weights[kMovingCapacity];
    cAnimInfo* infos[kMovingCapacity];
    float frame = 0.0f;
    float length = 0.0f;
    int first = -1;
    for (int i = 0; i < mPlaybacks.mCount; ++i) {
        if (mPlaybacks.mEntries[i].mMoveWeight != 0.0f) {
            if (first < 0)
                first = i;
            infos[i - first] = mPlaybacks.mEntries[i].mInfo;
            weights[i - first] = mPlaybacks.mEntries[i].mMoveWeight;
            lengths[i - first] =
                gAnimationProvider->QueryAnimationDuration(mPlaybacks.mEntries[i].mAnimName) - 1.0f;
            cAnimationEventList& events = infos[i - first]->GetEvents();
            int index = events.FindEventType(event);
            if (index < 0)
                return -1.0f;
            length += lengths[i - first] * weights[i - first];
            frame += events.GetEventTime(index) * weights[i - first];
        }
    }
    float time = frame - length * mPlaybacks.mEntries[first].mFraction;
    time /= infos[0]->GetDataRate();
    if (!ignoreRate && time > 0.0f && mPlaybacks.mEntries[first].mFit.mHasRate) {
        float end = frame / length;
        float from = Larger(mPlaybacks.mEntries[first].mFit.mRateStart,
                            mPlaybacks.mEntries[first].mFraction);
        float to = Smaller(mPlaybacks.mEntries[first].mFit.mRateEnd, end);
        if (from < to - 0.0001f) {
            float part = (to - from) / (end - mPlaybacks.mEntries[first].mFraction);
            time *= part * mPlaybacks.mEntries[first].mFit.mRate;
        }
    }
    return time;
}

// Lists the events the playing animations reached this frame and starts a repeating animation over.
// Returns whether one of the events needs a place.
int cAnimationNode::UpdateEvents(cWarpPlayback* playbacks, int count, int* last, int* found,
                                 int capacity, int* foundCount)
{
    if (!count)
        return 0;

    float lengths[kMovingCapacity];
    float weights[kMovingCapacity];
    cAnimInfo* infos[kMovingCapacity];
    int first = -1;
    int i;
    for (i = 0; i < count; ++i) {
        if (playbacks[i].mMoveWeight != 0.0f) {
            if (first < 0)
                first = i;
            infos[i - first] = playbacks[i].mInfo;
            weights[i - first] = playbacks[i].mMoveWeight;
            lengths[i - first] =
                gAnimationProvider->QueryAnimationDuration(playbacks[i].mAnimName) - 1.0f;
        }
    }

    int ended = 0;
    int needsPlace = 0;
    float from = playbacks[first].mLastFraction;
    float to = playbacks[first].mFraction;
    if (infos[0]->GetPlayback()->mLoop > 0) {
        if (to >= 1.0f) {
            needsPlace = (needsPlace != 0) |
                         (FindEvents(playbacks[first].mLastFraction, 1.0f, lengths, weights, infos,
                                     count - first, last, found, capacity, foundCount, 0) != 0);
            *last = -1;
            to -= 1.0f;
            from -= 1.0f;
            found[(*foundCount)++] = cAnimationEventList::kStartedOver;
            to = ClampBetween(0.0f, to, 1.0f);
            for (i = first; i < count; ++i)
                playbacks[i].mFraction = to;
        }
    } else {
        float frame = to * lengths[0];
        float lastFrame = lengths[0] - 2.0f;
        if (to >= 1.0f || frame >= lastFrame) {
            ended = 1;
            playbacks[first].mFraction = ClampBetween(0.0f, playbacks[first].mFraction, 1.0f);
        }
    }

    needsPlace = (needsPlace != 0) |
                 (FindEvents(from, playbacks[first].mFraction, lengths, weights, infos,
                             count - first, last, found, capacity, foundCount, ended) != 0);
    if (ended)
        found[(*foundCount)++] = cAnimationEventList::kEnded;

    if (first > 0) {
        if (playbacks[0].mInfo->GetPlayback()->mLoop > 0) {
            if (playbacks[0].mFraction >= 1.0f) {
                to = playbacks[0].mFraction - 1.0f;
                to = ClampBetween(0.0f, to, 1.0f);
                for (i = 0; i < first; ++i)
                    playbacks[i].mFraction = to;
            }
        }
    }
    return needsPlace;
}

// Goes on after *last. An event counts if the average of when it comes in the animations, as a
// fraction of each, is between from and to; one at the end of the animation needs includeEnd.
int cAnimationNode::FindEvents(float from, float to, const float* lengths, const float* weights,
                               cAnimInfo** infos, int count, int* last, int* found, int,
                               int* foundCount, int includeEnd)
{
    int anyPlaced = 0;
    int done = 0;
    cAnimationEventList* lists[kMovingCapacity];
    int index;
    for (index = 0; index < count; ++index)
        lists[index] = &infos[index]->GetEvents();
    for (index = *last + 1; index < lists[0]->GetCount() && !done; ++index) {
        float fraction = 0.0f;
        float total = 0.0f;
        float time;
        for (int i = 0; i < count && !done; ++i) {
            if (index < lists[i]->GetCount()) {
                time = lists[i]->GetEventTime(index);
                if (time >= 0.0f && time <= lengths[i]) {
                    fraction += time / lengths[i] * weights[i];
                    total += weights[i];
                }
            }
        }
        if (total > 0.0f)
            fraction /= total;
        else
            fraction = 2.0f;
        if (*last >= 0 || fraction >= from) {
            if (fraction <= to || (includeEnd && fraction <= 1.0f)) {
                found[(*foundCount)++] = index;
                *last = index;
                if (lists[0]->GetEvent(index)->GetTransformEvent())
                    anyPlaced = 1;
            } else {
                done = 1;
            }
        }
    }
    return anyPlaced;
}

// The state record with this name hash.
cState* cAnimationNode::FindState(unsigned int state)
{
    return cState::Find(state);
}

// Supplies the heading in radians for comparing animation directions.
float cAnimationNode::GetHeading()
{
    return mHeading;
}

// Updates the heading used by animation selection.
void cAnimationNode::SetHeading(float heading)
{
    mHeading = heading;
}

// An idle node counts as empty.
float cAnimationNode::GetAnimationTime(int entry)
{
    switch (entry) {
    case 1:
        entry = (mSlot + 1) % 3;
        break;
    case 2:
        entry = (mSlot + 2) % 3;
        break;
    case 0:
    default:
        entry = mSlot;
        break;
    }
    float time = mActive && mSlots[entry].GetInUse() ? mSlots[entry].mTime : -1.0f;
    return time;
}

// How many animations the last update played.
int cAnimationNode::GetPlaybackCount()
{
    return mPlaybacks.mCount;
}

// Only looks at the first animation, whatever the count.
int cAnimationNode::HasAbsoluteTranslation()
{
    int count = mPlaybacks.mCount;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i) {
        if (playback->mAbsTrans)
            return 1;
    }
    return 0;
}

// The choosers read it through the player.
void cAnimationNode::SetSlotAge(int slot)
{
    if (slot == mSlot)
        mSlotAge = 0;
    else if (slot == (mSlot + 2) % 3)
        mSlotAge = 2;
    else if (slot == (mSlot + 1) % 3)
        mSlotAge = 1;
    else
        mSlotAge = -1;
}

// A zero input leaves the current animation selection code in place.
void cAnimationNode::SetAnimationCode(int code)
{
    if (code) {
        mAnimationCode = code;
    }
}

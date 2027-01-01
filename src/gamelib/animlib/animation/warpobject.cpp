// The body the animations pose.
#include "gamelib/animlib/posemath.h"

// Switches of the debug menu that show the still pose of all or a part of a player.
bool gForceBindPoseAll = false;
bool gForceBindPoseBody = false;
bool gForceBindPoseFace = false;
bool gForceBindPoseHands = false;

// The work poses of the two layers, and the hands' bones for both.
float* gWorkPoses[3] = {0, 0, 0};
// The bones that each layer of a pose moves.
EAGLAnim::BoneMask gLayerBones[4];

COORD4 cWarpObject::sLeftEyeTurn;
COORD4 cWarpObject::sHatTurn;
int cWarpObject::sPoseSize;
int cWarpObject::sPoseGroupCount;
int cWarpObject::sUnusedCount;

// The first body also makes what all of them share: the two work poses, the hands' bones and the
// four masks, which are the body without the face and the hands, the face, the two hands, and the
// hips with the player's path.
cWarpObject::cWarpObject(cChooseContext* context, EAGLAnim::Skeleton* skeleton, int hipsNode)
{
    mUnk10 = 0;
    mContext = context;
    mSkeleton = skeleton;
    int boneCount = skeleton->GetBoneCount();
    sPoseSize = boneCount * 12;
    sPoseGroupCount = (sPoseSize + 3) / 4;
    mBoneCount = boneCount;
    int faceCount = gAnimationProvider->GetFaceNodeCount();
    int rightCount = gAnimationProvider->GetRightFingerNodeCount();
    int leftCount = gAnimationProvider->GetLeftFingerNodeCount();
    int i;
    if (!gWorkPoses[0]) {
        gWorkPoses[0] = new ((cMemHeap*)0x400) float[sPoseSize];
        gWorkPoses[1] = new ((cMemHeap*)0x400) float[sPoseSize];
        gWorkPoses[2] = new ((cMemHeap*)0x400) float[(leftCount + rightCount) * 12];
        skeleton->GetStillPose(gWorkPoses[0], 0);
        skeleton->GetStillPose(gWorkPoses[1], 0);
        MEM_copy(gWorkPoses[2],
                 &gWorkPoses[0][gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 rightCount * 12 * sizeof(float));
        MEM_copy(&gWorkPoses[2][rightCount * 12],
                 &gWorkPoses[0][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 leftCount * 12 * sizeof(float));
        GetBoneRotation(gWorkPoses[0], gAnimationProvider->GetLeftEyeNodeIndex(), &sLeftEyeTurn);
        if (gAnimationProvider->GetHatNodeIndex() != -1)
            GetBoneRotation(gWorkPoses[0], gAnimationProvider->GetHatNodeIndex(), &sHatTurn);
        gLayerBones[kBody].SetAll(true);
        for (i = gAnimationProvider->GetFirstFaceNodeIndex(); i < gAnimationProvider->GetFirstFaceNodeIndex() + faceCount; ++i) {
            gLayerBones[kFace].SetBone(i, true);
            gLayerBones[kBody].SetBone(i, false);
        }
        for (i = gAnimationProvider->GetRightThumbNodeIndex();
             i < gAnimationProvider->GetRightThumbNodeIndex() + rightCount; ++i) {
            gLayerBones[kHands].SetBone(i, true);
            gLayerBones[kBody].SetBone(i, false);
        }
        for (i = gAnimationProvider->GetLeftThumbNodeIndex();
             i < gAnimationProvider->GetLeftThumbNodeIndex() + leftCount; ++i) {
            gLayerBones[kHands].SetBone(i, true);
            gLayerBones[kBody].SetBone(i, false);
        }
        gLayerBones[kHipsAndPath].SetBone(gAnimationProvider->GetTrajectoryNodeIndex(), true);
        gLayerBones[kHipsAndPath].SetBone(gAnimationProvider->GetHipsNodeIndex(), true);
    }
    mPose = new ((cMemHeap*)0x400) float[sPoseSize];
    MEM_copy(mPose, gWorkPoses[0], sPoseSize * sizeof(float));
    mShownPose = new ((cMemHeap*)0x400) float[sPoseSize];
    MEM_copy(mShownPose, gWorkPoses[0], sPoseSize * sizeof(float));
    for (i = 0; i < kSlotCount; ++i) {
        mSlots[i].mKey = 0;
        mSlots[i].mAnimation = 0;
        mSlots[i].mAuxiliary = 0;
    }
    for (i = 0; i < kSlotCount; ++i) {
        mAlternateSlots[i].mKey = 0;
        mAlternateSlots[i].mAnimation = 0;
        mAlternateSlots[i].mAuxiliary = 0;
    }
}

// All poses, this player's and the shared ones, start as the bare skeleton stands.
void cWarpObject::ResetPose()
{
    mSkeleton->GetStillPose(gWorkPoses[0], 0);
    mSkeleton->GetStillPose(gWorkPoses[1], 0);
    mSkeleton->GetStillPose(mPose, 0);
    mSkeleton->GetStillPose(mShownPose, 0);
}

// Goes through both sets of slots without a visible effect.
void cWarpObject::OnAnimationsReplaced()
{
    int i;
    for (i = 0; i < kSlotCount; ++i) {
    }
    for (i = 0; i < kSlotCount; ++i) {
    }
}

// The shared poses go away with the first player that does.
cWarpObject::~cWarpObject()
{
    if (mPose) {
        delete[] mPose;
        mPose = 0;
    }
    if (mShownPose) {
        delete[] mShownPose;
        mShownPose = 0;
    }
    delete[] gWorkPoses[0];
    delete[] gWorkPoses[1];
    delete[] gWorkPoses[2];
    gWorkPoses[0] = 0;
    gWorkPoses[1] = 0;
    gWorkPoses[2] = 0;
    ReleaseAll();
}

// Each pass starts with all marks clear in its selected bank.
void cWarpObject::ClearSlotMarks(int flags)
{
    Slot* slots = mSlots;
    if (flags & kAlternateBank) {
        slots = mAlternateSlots;
    }
    for (int index = 0; index < kSlotCount; ++index) {
        slots[index].mMarked = 0;
    }
}

// Runs at the end of a pose, so an animation that is no longer played gives its memory back.
void cWarpObject::ReleaseUnmarked(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked && slots[i].mKey) {
            gAnimationProvider->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
        }
    }
}

// Prefers a free slot to one whose animation was not used in this pose.
int cWarpObject::TakeSlot(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mKey) {
            slots[i].mMarked = 1;
            return i;
        }
    }
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked) {
            gAnimationProvider->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mMarked = 1;
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
            return i;
        }
    }
    return -1;
}

// Returns -1 if the bank has no entry for the key.
int cWarpObject::MarkSlotByKey(int flags, unsigned int key, float)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int index = 0; index < kSlotCount; ++index) {
        if (key == slots[index].mKey) {
            slots[index].mMarked = 1;
            return index;
        }
    }
    return -1;
}

// The slots are marked as the animations are found again.
void cWarpObject::Begin(int flags)
{
    if (flags & kAlternateBank)
        mUnk10 = 0;
    else
        mUnk10 = 1;
    ClearSlotMarks(flags);
    mPosedParts = 0;
}

// After the second set the hands' bones go back as they were before it.
void cWarpObject::Finish(int flags)
{
    ReleaseUnmarked(flags);
    if ((flags & kAlternateBank) && mPosedParts) {
        int rightCount = gAnimationProvider->GetRightFingerNodeCount();
        int leftCount = gAnimationProvider->GetLeftFingerNodeCount();
        if (mPosedParts & 1) {
            MEM_copy(&gWorkPoses[0][gAnimationProvider->GetRightThumbNodeIndex() * 12], gWorkPoses[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&gWorkPoses[0][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                     &gWorkPoses[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
        if (mPosedParts & 2) {
            MEM_copy(&gWorkPoses[1][gAnimationProvider->GetRightThumbNodeIndex() * 12], gWorkPoses[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&gWorkPoses[1][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                     &gWorkPoses[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
    }
}

// Puts the eyes and the hat where the player's model has them.
void cWarpObject::PlaceFace(int level)
{
    cChooseContext* context = mContext;
    if (level == 0) {
        COORD3 left;
        COORD3 right;
        context->GetLeftEyePoint(&left);
        context->GetRightEyePoint(&right);
        ScaleBy(left, 4.235f);
        ScaleBy(right, 4.235f);
        SetBonePosition(mShownPose, gAnimationProvider->GetLeftEyeNodeIndex(), left);
        SetBonePosition(mShownPose, gAnimationProvider->GetRightEyeNodeIndex(), right);
    }
    int hat = gAnimationProvider->GetHatNodeIndex();
    if (hat != -1) {
        COORD3 scale;
        context->GetHatScale(&scale);
        SetBoneScale(mShownPose, hat, scale);
        if (!context->IsFaceHidden()) {
            COORD3 position;
            context->GetHatPoint(&position);
            ScaleBy(position, 4.235f);
            SetBonePosition(mShownPose, hat, position);
            SetBoneRotation(mShownPose, hat, sHatTurn);
        }
    }
}

// An animation that finds no slot is still timed: mMissing keeps its length.
int cWarpObject::LoadAnimations(int flags, cWarpPlayback* playbacks, int count, int* slots)
{
    int alternate = flags & kAlternateBank;
    int found = 1;
    Slot* bank = alternate ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < count; ++i)
        slots[i] = MarkSlotByKey(flags, playbacks[i].mAnimName, playbacks[i].mFraction);
    for (i = 0; i < count; ++i) {
        if (slots[i] < 0) {
            cAnimInfo* info = playbacks[i].mInfo;
            int slot = TakeSlot(flags);
            if (slot < 0) {
                mMissing.mDuration = 0.0f;
                mMissing.mAnimation = 0;
                mMissing.mAuxiliary = 0;
                found = 0;
                mMissing.mKey = playbacks[i].mAnimName;
                cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                if (events.GetCount()) {
                    float time = events.GetEventTime(events.GetCount() - 1);
                    mMissing.mDuration = (int)(time + 1.0f);
                }
            } else {
                bank[slot].mDuration = 0.0f;
                bank[slot].mAnimation = 0;
                bank[slot].mAuxiliary = 0;
                gAnimationProvider->AcquireAnimationResource(playbacks[i].mAnimName,
                                                       &bank[slot].mDuration,
                                                       &bank[slot].mAnimation,
                                                       &bank[slot].mAuxiliary);
                // FAKEMATCH: never true here; the addresses below are worked out again behind it.
                if (slot < 0 && !info)
                    found = 0;
                if (!bank[slot].mAnimation)
                    found = 0;
                if (!alternate && bank[slot].mDuration == 0.0f) {
                    cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                    if (events.GetCount()) {
                        float time = events.GetEventTime(events.GetCount() - 1);
                        bank[slot].mDuration = (int)(time + 1.0f);
                    }
                }
                bank[slot].mKey = playbacks[i].mAnimName;
            }
            slots[i] = slot;
        }
    }
    return found;
}

// An animation that is not loaded moves on too, as long as its length is known.
void cWarpObject::Advance(cWarpPlayback* playbacks, int count, int flags)
{
    if (!count)
        return;
    Slot* bank = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int slots[cPlaybackList::kCapacity];
    LoadAnimations(flags, playbacks, count, slots);
    for (int i = 0; i < count; ++i) {
        int slot = slots[i];
        float duration = 0.0f;
        if (slot >= 0)
            duration = bank[slot].mDuration;
        else
            duration = mMissing.mDuration;
        playbacks[i].mLastFraction = playbacks[i].mFraction;
        cAnimInfo* info = playbacks[i].mInfo;
        if (duration > 0.0f)
            AdvanceFraction(info, &playbacks[i].mFraction, duration,
                            playbacks[i].mFrameTime);
    }
}

// The first animation is read into one of the shared poses, each further one into the other; then
// the two are blended there. The last one is read into the body's own pose. A part of the body is
// made in the shared poses alone, and its bones are copied over.
void cWarpObject::Pose(cWarpPlayback* playbacks, int count, int flags, int part)
{
    float* pose = (flags & kAlternateBank) ? mShownPose : mPose;
    if (!count || gForceBindPoseAll || gForceBindPoseBody) {
        if (part == kBody) {
            mSkeleton->GetStillPose(pose, 0);
            if (gForceBindPoseBody)
                return;
        }
        if (!count || gForceBindPoseAll)
            return;
    }

    int work = 0;
    float total = 0.0f;
    float* workPose = 0;
    int mirrored = (flags & kAlternateBank) ? mContext->IsShownMirrored() : mContext->IsMirrored();
    if (part == kBody)
        mPlayback.Reset();
    int slots[cPlaybackList::kCapacity];
    COORD3 offset;
    if (!LoadAnimations(flags, playbacks, count, slots))
        return;
    Slot* bank = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < count; ++i) {
        const cAnimPlaybackSettings* settings = 0;
        float weight = playbacks[i].mWeight;
        float start = 0.0f;
        float length = bank[slots[i]].mDuration - 1.0f;
        float last = length;
        if (playbacks[i].mInfo)
            settings = playbacks[i].mInfo->GetPlayback();
        bool loops = settings && settings->mLoop; // Not used: the test below asks again.
        if (i == count - 1 && part == kBody) {
            workPose = pose;
        } else {
            workPose = gWorkPoses[work];
            if (part == kHands)
                mPosedParts |= 1 << work;
        }
        float from = playbacks[i].mLastFraction * length + start;
        float to = playbacks[i].mFraction * length + start;
        if (!(flags & (kMoving | kInPlace)))
            from = to;
        else if (to > last && settings && settings->mLoop)
            to = start + (to - last);
        int absTrans = playbacks[i].mAbsTrans;
        if (!gKeepHipsPlace)
            EvalAnimation(bank[slots[i]].mAnimation, bank[slots[i]].mAuxiliary, from, to, start,
                          length, workPose, part, absTrans && !(flags & kInPlace),
                          (flags & kWithHands) != 0);
        else
            EvalAnimation(bank[slots[i]].mAnimation, bank[slots[i]].mAuxiliary, from, to, start,
                          length, workPose, part, absTrans, (flags & kWithHands) != 0);
        bool mirror = settings->mMirror;
        if (mContext->IsFlipped())
            mirror = !mirror;
        if (mirror)
            mSkeleton->MirrorPose(0, gAnimationProvider->GetTrajectoryNodeIndex(), workPose, workPose,
                                  true);
        if (part == kBody) {
            if (!playbacks[i].mStarted) {
                COORD4 rotation;
                GetBoneRotation(workPose, gAnimationProvider->GetTrajectoryNodeIndex(), &rotation);
                playbacks[i].mPathHeading = QuaternionRoll(AsQuat(rotation));
                if (mirrored)
                    playbacks[i].mPathHeading = -playbacks[i].mPathHeading;
                if (playbacks[i].mFit.mHasTurn)
                    playbacks[i].mPathHeading += playbacks[i].mFit.mTurn;
                if (absTrans) {
                    COORD3 angles = mContext->GetAnimVector32C();
                    playbacks[i].mPathHeading = angles.y - playbacks[i].mPathHeading;
                    if (mirrored)
                        playbacks[i].mPathHeading = -playbacks[i].mPathHeading;
                }
                playbacks[i].mStarted = 1;
            }
            if (absTrans) {
                float heading = playbacks[i].mPathHeading;
                if (flags & kAlternateBank)
                    offset = mContext->GetAnimVector338();
                else
                    offset = mContext->GetAnimVector320();
                PlaceHips(heading, heading, workPose, mContext->GetModelScale(), offset, mirrored);
            } else {
                float heading = playbacks[i].mHeading - playbacks[i].mPathHeading;
                if (mirrored)
                    heading = -heading;
                if (flags & kInPlace)
                    offset = gZeroCoord3;
                else
                    offset = mContext->GetModelPosition();
                if ((flags & kMoving) && playbacks[i].mFit.mHasOffset &&
                    playbacks[i].mLastFraction >= playbacks[i].mFit.mOffsetStart &&
                    playbacks[i].mFraction <= playbacks[i].mFit.mOffsetEnd) {
                    COORD3 position;
                    GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
                    float share = 0.0f;
                    if (playbacks[i].mFit.mOffsetEnd == playbacks[i].mFit.mOffsetStart) {
                        if (playbacks[i].mFraction >= playbacks[i].mFit.mOffsetEnd)
                            share = 1.0f;
                    } else {
                        float begin = playbacks[i].mLastFraction > playbacks[i].mFit.mOffsetStart
                                          ? playbacks[i].mLastFraction
                                          : playbacks[i].mFit.mOffsetStart;
                        float end = playbacks[i].mFraction < playbacks[i].mFit.mOffsetEnd
                                        ? playbacks[i].mFraction
                                        : playbacks[i].mFit.mOffsetEnd;
                        share = (end - begin) /
                                (playbacks[i].mFit.mOffsetEnd - playbacks[i].mFit.mOffsetStart);
                    }
                    if (mirror) {
                        position.x += playbacks[i].mFit.mOffset.x * -share;
                        position.y += playbacks[i].mFit.mOffset.y * share;
                        position.z += playbacks[i].mFit.mOffset.z * -share;
                    } else {
                        AddTo(position, Scale(playbacks[i].mFit.mOffset, share));
                    }
                    SetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), position);
                }
                PlaceHips(heading, heading, workPose, mContext->GetModelScale(), offset, mirrored);
            }
        }
        total += weight;
        if (part == kBody && settings) {
            if (i == 0)
                mPlayback.CopyFrom(settings);
            else if (i > 0)
                mPlayback.Combine(settings);
        }
        if (i > 0) {
            float share = 1.0f;
            if (total != 0.0f)
                share = weight / total;
            BlendPose(workPose, gWorkPoses[(work + 1) % 2], share, part);
        }
        ++work;
        work %= 2;
    }

    if (part == kFace) {
        if (gForceBindPoseFace || gForceBindPoseAll)
            mSkeleton->GetStillPose(workPose, 0);
        MEM_copy(&pose[gAnimationProvider->GetFirstFaceNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetFirstFaceNodeIndex() * 12],
                 gAnimationProvider->GetFaceNodeCount() * 12 * sizeof(float));
    } else if (part == kHands) {
        // Each hand is copied with the other one's count of bones; both have eight.
        if (gForceBindPoseHands || gForceBindPoseAll)
            mSkeleton->GetStillPose(workPose, 0);
        MEM_copy(&pose[gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 gAnimationProvider->GetLeftFingerNodeCount() * 12 * sizeof(float));
        MEM_copy(&pose[gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 gAnimationProvider->GetRightFingerNodeCount() * 12 * sizeof(float));
    } else if (part == kBody) {
        if (flags & kMoving) {
            COORD4 rotation;
            GetBoneRotation(pose, gAnimationProvider->GetTrajectoryNodeIndex(), &rotation);
            float heading = QuaternionRoll(AsQuat(rotation));
            if (mirrored)
                heading = -heading;
            for (i = 0; i < count; ++i) {
                if (!playbacks[i].mAbsTrans)
                    playbacks[i].mPathHeading += heading - playbacks[i].mHeading;
                playbacks[i].mHeading = heading;
            }
            ReportHips(pose);
        }
        if (!gKeepHipsPlace) {
            CenterHips(pose, 1);
        } else {
            COORD3 position = gZeroCoord3;
            GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
            position.y = mContext->GetModelPosition().y;
            gHipsPlace = position;
            CenterHips(pose, 1);
        }
    }
}

// Nothing in the game's poses moves the player this way.
cSceneObject cWarpObject::GetMovement(float)
{
    cSceneObject movement;
    movement.SetPosition(gZeroCoord3);
    movement.SetAngles(gZeroCoord3);
    return movement;
}

// Animations run at their own rate, 60 frames a second when none is recorded.
void cWarpObject::AdvanceFraction(cAnimInfo* info, float* fraction, float duration, float time)
{
    const cAnimPlaybackSettings* settings = 0;
    if (info)
        settings = info->GetPlayback();
    float frames = duration - 1.0f;
    float frame = *fraction * frames;
    float rate = 0.0f;
    float speed = 1.0f;
    if (settings) {
        rate = settings->mDataRate;
        speed = 1.0f;
    }
    if (rate <= 0.0f)
        rate = 60.0f;
    if (speed <= 0.0f)
        speed = 1.0f;
    float step = time * rate * speed;
    frame += step;
    *fraction = frame / frames;
}

// Without the player's path the hips move by what the animation moved them since the frame before,
// also when it starts over in between; start is its first frame and length how many follow.
void cWarpObject::EvalAnimation(EAGLAnim::FnAnim* animation, EAGLAnim::FnAnim* auxiliary,
                                float from, float to, float start, float length, float* pose,
                                int mask, int absTrans, int withHands)
{
    int hips = gAnimationProvider->GetHipsNodeIndex();
    if (!animation) {
        if (!mask)
            mSkeleton->GetStillPose(pose, 0);
        return;
    }
    if (!mask) {
        if (absTrans) {
            animation->EvalSQT(to, pose, 0);
        } else {
            animation->EvalSQT(from, pose, 0);
            if (to == from) {
                CenterHips(pose, 0);
            } else {
                COORD3 before;
                GetBonePosition(pose, hips, &before);
                if (to < from) {
                    COORD3 end;
                    COORD3 begin;
                    COORD3 after;
                    COORD3 moved;
                    float last = start + length;
                    animation->EvalSQT(last, pose, 0);
                    GetBonePosition(pose, hips, &end);
                    animation->EvalSQT(start, pose, 0);
                    GetBonePosition(pose, hips, &begin);
                    if (to > start) {
                        animation->EvalSQT(to, pose, 0);
                        GetBonePosition(pose, hips, &after);
                    } else {
                        after = begin;
                    }
                    moved.x = end.x - before.x + after.x - begin.x;
                    moved.y = after.y;
                    moved.z = end.z - before.z + after.z - begin.z;
                    SetBonePosition(pose, hips, moved);
                    return;
                }
                if (to > 0.0f) {
                    COORD3 after;
                    animation->EvalSQT(to, pose, 0);
                    GetBonePosition(pose, hips, &after);
                    after.x -= before.x;
                    after.z -= before.z;
                    SetBonePosition(pose, hips, after);
                }
            }
        }
    }
    if (auxiliary && withHands)
        auxiliary->EvalSQT(to, pose, 0);
}

// The result replaces the first pose.
void cWarpObject::BlendPose(float* pose, const float* other, float weight, int mask)
{
    EAGLAnim::FnPoseBlender::Blend(mBoneCount, weight, other, pose, pose, &gLayerBones[mask]);
}

// The height goes to the player on its own first, then with the player's own height in its place.
void cWarpObject::ReportHips(float* pose)
{
    COORD3 position;
    GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
    mContext->SetHipsHeight(position.y);
    position.y = mContext->GetModelPosition().y;
    mContext->SetChooserPosition(position);
}

// Asks for the node in the world, from the pose being made.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat)
{
    return GetNode(node, position, rotation, quat, kPlaced | kWorkPose);
}

// The rotation comes as a quaternion if one is asked for, else as a matrix.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat, int flags)
{
    EAGL::Transform transform;
    GetNodeTransform(node, &transform, flags);
    if (!quat) {
        MATRIX3 unusedRotation;
        COORD3 unusedPosition;
        transform.ExtractRotTrans(rotation ? rotation : &unusedRotation,
                                  position ? position : &unusedPosition);
    } else {
        COORD4 translation;
        transform.ExtractQuatTrans(quat, &translation);
        if (position)
            *position = *(COORD3*)&translation;
    }
    return 1;
}

// A player that is mirrored, or left-handed in a right-handed animation, has the x axis turned.
void cWarpObject::GetNodeTransform(int node, EAGL::Transform* transform, int flags)
{
    cChooseContext* context = mContext;
    EAGL::Transform* nodes = EAGLAnimationBuffer;
    int mirrored;
    if (flags & kWorkPose) {
        mSkeleton->PoseSQTToGlobal(mPose, nodes, 0);
        mirrored = context->IsMirrored();
    } else {
        mirrored = context->IsShownMirrored();
        mSkeleton->PoseSQTToGlobal(mShownPose, nodes, 0);
    }
    if (flags & kPlaced) {
        if (flags & kWorkPose) {
            COORD3 position = gZeroCoord3;
            COORD3 scale = context->GetModelScale();
            if (!gKeepHipsPlace) {
                position = context->GetModelPosition();
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            } else {
                position = gHipsPlace;
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            }
        } else {
            *transform = *context->GetPoseTransform();
        }
    } else {
        COORD3 scale = context->GetModelScale();
        transform->BuildScale(scale.x, scale.y, scale.z, 1.0f);
    }
    if (mirrored)
        transform->PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
    transform->PreMult(nodes[node]);
}

// Both sets of slots are empty afterwards.
void cWarpObject::ReleaseAll()
{
    for (int i = 0; i < kSlotCount; ++i) {
        if (mSlots[i].mAnimation)
            gAnimationProvider->ReleaseAnimationResource(mSlots[i].mKey, mSlots[i].mAnimation,
                                                   mSlots[i].mAuxiliary);
        if (mAlternateSlots[i].mAnimation)
            gAnimationProvider->ReleaseAnimationResource(mAlternateSlots[i].mKey,
                                                   mAlternateSlots[i].mAnimation,
                                                   mAlternateSlots[i].mAuxiliary);
        mSlots[i].mKey = 0;
        mSlots[i].mAnimation = 0;
        mSlots[i].mAuxiliary = 0;
        mAlternateSlots[i].mKey = 0;
        mAlternateSlots[i].mAnimation = 0;
        mAlternateSlots[i].mAuxiliary = 0;
    }
}

// Only the height stays, in units of the player's own size if unscale is set.
void cWarpObject::CenterHips(float* pose, int unscale)
{
    COORD3 position;
    int hips = gAnimationProvider->GetHipsNodeIndex();
    GetBonePosition(pose, hips, &position);
    position.x = 0.0f;
    position.z = 0.0f;
    if (unscale)
        position.y /= mContext->GetModelScale().y;
    SetBonePosition(pose, hips, position);
}

// The hips and the player's path are both turned; a mirrored player's hips are on the other side.
void cWarpObject::PlaceHips(float heading, float turn, float* pose, COORD3 scale, COORD3 offset,
                            int mirrored)
{
    offset.y = 0.0f;
    int hips = gAnimationProvider->GetHipsNodeIndex();
    int trajectory = gAnimationProvider->GetTrajectoryNodeIndex();
    COORD3 placed;
    COORD3 position;
    COORD4 rotation;
    COORD4 pathRotation;
    COORD4 turned;
    COORD4 hipsRotation;
    GetBoneRotation(pose, trajectory, &pathRotation);
    GetBoneRotation(pose, hips, &hipsRotation);
    GetBonePosition(pose, hips, &position);
    MakeHeadingTurn(&turned, heading);
    MultiplyTurns(hipsRotation, turned, &rotation);
    position.x *= scale.x;
    position.y *= scale.y;
    position.z *= scale.z;
    if (turn == heading) {
        TurnVector(turned, position, &placed);
    } else {
        float s = sinf(turn);
        float c = cosf(turn);
        placed.x = position.x * c + position.z * s;
        placed.y = position.y;
        placed.z = position.z * c - position.x * s;
    }
    if (mirrored)
        placed.x = -placed.x;
    AddTo(placed, offset);
    SetBoneRotation(pose, hips, rotation);
    SetBonePosition(pose, hips, placed);
    MultiplyTurns(pathRotation, turned, &rotation);
    SetBoneRotation(pose, trajectory, rotation);
}

// The hands' bones come from the auxiliary animation, so it is only read when one of them is asked
// for. The turn of the hips is that of the player's path.
int cWarpObject::SampleNodes(unsigned int animName, int count, int* nodes, float time, int mirrored,
                             COORD3* positions, COORD4* quats, float* unused, MATRIX3* rotations,
                             float* length, float step, int times)
{
    cAnimationProvider* provider = gAnimationProvider;
    int record = provider->GetChooserRecordIndex();
    int hips = gAnimationProvider->GetHipsNodeIndex();
    int trajectory = gAnimationProvider->GetTrajectoryNodeIndex();
    EAGLAnim::FnAnim* animation;
    EAGLAnim::FnAnim* auxiliary;
    float duration;
    if (nodes[0] == -1)
        return 0;
    provider->AcquireAnimationResource(animName, &duration, &animation, &auxiliary);
    if (!animation)
        return 0;
    if (length)
        *length = duration;
    if (time < 0.0f)
        time = duration;
    if (unused || positions || quats || rotations) {
        int i;
        int needsAuxiliary = 0;
        for (i = 0; i < count && !needsAuxiliary; ++i) {
            if (nodes[i] != hips && nodes[i] != record && nodes[i] != trajectory)
                needsAuxiliary = 1;
        }
        EAGL::Transform* transforms = EAGLAnimationBuffer;
        for (int t = 0; t < times; ++t) {
            animation->EvalSQT(time, gWorkPoses[0], 0);
            if (needsAuxiliary)
                auxiliary->EvalSQT(time, gWorkPoses[0], 0);
            if (mirrored)
                mSkeleton->MirrorPose(0, trajectory, gWorkPoses[0], gWorkPoses[0], true);
            mSkeleton->PoseSQTToGlobal(gWorkPoses[0], transforms, 0);
            for (i = 0; i < count; ++i) {
                int node = nodes[i];
                if (node == record)
                    node = hips;
                if (!rotations) {
                    if (quats || positions) {
                        COORD4 quat;
                        COORD4 translation;
                        transforms[node].ExtractQuatTrans(&quat, &translation);
                        if (positions) {
                            positions->x = translation.x;
                            positions->y = translation.y;
                            positions->z = translation.z;
                            ++positions;
                        }
                        if (node == hips)
                            transforms[trajectory].ExtractQuatTrans(&quat, &translation);
                        if (quats)
                            *quats++ = quat;
                    }
                } else {
                    COORD3 translation;
                    transforms[node].ExtractRotTrans(rotations, &translation);
                    if (positions)
                        *positions++ = translation;
                    if (node == hips)
                        transforms[trajectory].ExtractRotTrans(rotations, &translation);
                    ++rotations;
                }
            }
            time += step;
        }
    }
    provider->ReleaseAnimationResource(animName, animation, auxiliary);
    return 1;
}

// Splits the turn from one direction to another between the eyes and the neck; the head gets the
// same turn as the neck. The eyes go first and give their part back as the head follows. Nobody
// turns by more than a quarter circle.
float SplitTurn(int gradual, float weight, const COORD3& from, const COORD3& to, COORD4* eyesTurn,
                COORD4* neckTurn)
{
    float cosine = DotProduct(from, to);
    float angle;
    float share = gCurveInterpolator->Interpolate(0.0f, 1.0f, 0.0f, 0.0f, weight);
    if (cosine >= 0.999f) {
        angle = 0.0f; // Not used on this path.
        eyesTurn->x = eyesTurn->y = eyesTurn->z = 0.0f;
        neckTurn->x = neckTurn->y = neckTurn->z = 0.0f;
        eyesTurn->w = neckTurn->w = 1.0f;
    } else {
        angle = acosf(cosine);
        if (angle > 3.14159265f / 2.0f)
            angle = 3.14159265f / 2.0f;
        float rest;
        if (weight < 0.5f)
            rest = gCurveInterpolator->Interpolate(0.0f, 1.0f, 0.0f, 0.0f, weight * 2.0f) - share * 0.8f;
        else
            rest = 1.0f - share * 0.8f;
        float eyesAngle = angle * rest;
        angle *= 0.4f;
        if (gradual)
            angle *= share;
        COORD3 axis = CrossProduct(from, to);
        MakeAxisTurn(axis, angle, neckTurn);
        MakeAxisTurn(axis, eyesAngle, eyesTurn);
    }
    return share;
}

// Works in the space of a head that looks straight ahead. While the head turns from one place to
// the next, both turns are put together; else the head and neck go from where the animation has
// them to the new turn.
void cWarpObject::LookAt(float weight, const COORD3& target, int hasLast, COORD3* lastTarget)
{
    int neck = gAnimationProvider->GetNeckNodeIndex();
    int head = gAnimationProvider->GetHeadNodeIndex();
    COORD4 neckTurn;
    COORD4 headTurn;
    COORD4 eyeTurn;
    COORD3 look;
    EAGL::Transform inverse;
    EAGL::Transform transform;
    GetBoneRotation(mShownPose, neck, &eyeTurn);
    look = QuaternionToAngles(AsQuat(eyeTurn)); // Replaced below before it is used.
    COORD4 eyes; // Worked out in each case, but the eyes of the pose are not turned.
    COORD3 ahead;
    COORD4 newHead;
    COORD4 newNeck;
    COORD4 eyesPart;
    GetBoneRotation(mShownPose, neck, &neckTurn);
    SetBoneRotation(mShownPose, neck, gZeroCoord4);
    GetBoneRotation(mShownPose, head, &headTurn);
    SetBoneRotation(mShownPose, head, gZeroCoord4);
    GetNodeTransform(head, &transform, kPlaced);
    transform.Inverse(inverse);
    inverse.TransformPoint(target, look);
    if (look.x < 0.0f)
        look.x = 0.0f;
    look = Normalize(look);

    ahead.y = 1.0f;
    ahead.x = ahead.z = 0.0f;
    if (hasLast) {
        COORD4 lastEyesPart;
        COORD4 lastNeckPart;
        COORD4 nextNeckPart;
        COORD4 nextEyesPart;
        COORD3 last;
        inverse.TransformPoint(*lastTarget, last);
        last = Normalize(last);
        SplitTurn(0, 1.0f, ahead, last, &lastEyesPart, &lastNeckPart);
        SplitTurn(1, weight, last, look, &nextEyesPart, &nextNeckPart);
        MultiplyTurns(lastNeckPart, nextNeckPart, &newHead);
        newNeck = newHead;
        MultiplyTurns(sLeftEyeTurn, lastEyesPart, &eyesPart);
        MultiplyTurns(eyesPart, nextEyesPart, &eyes);
    } else {
        COORD4 neckPart;
        float share = SplitTurn(1, weight, ahead, look, &eyesPart, &neckPart);
        if (weight < 1.0) {
            BlendTurns(headTurn, neckPart, share, &newHead);
            BlendTurns(neckTurn, neckPart, share, &newNeck);
            MultiplyTurns(eyeTurn, eyesPart, &eyes);
        } else {
            newHead = neckPart;
            newNeck = neckPart;
            MultiplyTurns(sLeftEyeTurn, eyesPart, &eyes);
        }
    }
    SetBoneRotation(mShownPose, head, newHead);
    SetBoneRotation(mShownPose, neck, newNeck);
}

// cGeneralRotationWarp, cSetPosRotWarp and cFudgePosRotWarp are named by their tuning tables.
// The candidate source path is inferred within the existing animation unity object.
#include "common/animation/rotationwarp.h"
#include "common/animation/chooser.h"

const char* cGeneralRotationWarp::sName = "cGeneralRotationWarp";
unsigned int cGeneralRotationWarp::sTypeId = HashString(sName, 0);

// Starts the heading adjustment at zero.
cGeneralRotationWarp::cGeneralRotationWarp() : cAnimationWarp(sTypeId) {
    mDirection = 0.0f;
}

// Exposes the heading adjustment to the tuning system.
void cGeneralRotationWarp::Register() {
    AddFloat("Direction", &mDirection, "-6.29,6.29,3", 0);
}

// Tears down the direction tuning record.
cGeneralRotationWarp::~cGeneralRotationWarp() {
}

// Looks the player up and leaves them as they are.
void cGeneralRotationWarp::Apply(cWarpPlayback*, cChoice*, cChooseContext* context, cWarpObject*) {
    // FAKEMATCH: a local that nothing uses gives the stack frame its size.
    char unused[0x220];
    context->GetPlayer();
}

// Builds a fresh heading warp on the game's main heap.
cTunables* cGeneralRotationWarp::Create() {
    return new (cMemHeap::sMain) cGeneralRotationWarp;
}

const char* cSetPosRotWarp::sName = "cSetPosRotWarp";
unsigned int cSetPosRotWarp::sTypeId = HashString(sName, 0);

// Leaves the player's position and heading alone until either adjustment is enabled.
cSetPosRotWarp::cSetPosRotWarp() : cAnimationWarp(sTypeId) {
    mSetDirection = false;
    mSetPosition = false;
}

// Makes the saved heading and position independent options in the tuning data.
void cSetPosRotWarp::Register() {
    AddBool("SetDir", &mSetDirection, 0, 0);
    AddBool("SetPos", &mSetPosition, 0, 0);
}

// Tears down the saved-placement tuning record.
cSetPosRotWarp::~cSetPosRotWarp() {
}

// Puts the player at the place and the heading set for them, when the animation starts or starts over.
void cSetPosRotWarp::Apply(cWarpPlayback* playback, cChoice* choice, cChooseContext* context,
                           cWarpObject*) {
    int count = choice->mAssetCount;
    if (playback->mFraction < playback->mLastFraction || playback->mLastFraction == 0.0f
        || count == 0) {
        cPlayer* player = context->GetPlayer();
        if (mSetPosition) {
            player->SetPosition(player->GetVec320());
        }
        if (mSetDirection) {
            player->SetWrappedHeading(player->GetVec32C().y);
        }
    }
}

// Builds a fresh saved-placement warp on the game's main heap.
cTunables* cSetPosRotWarp::Create() {
    return new (cMemHeap::sMain) cSetPosRotWarp;
}

const char* cFudgePosRotWarp::sName = "cFudgePosRotWarp";

// Registers this kind of event-driven warp with the tuning system.
cFudgePosRotWarp::cFudgePosRotWarp() : cAnimationWarp(0x1B26D314) {
}

// Registers which events start, end and enter the warp and which event carries its target.
void cFudgePosRotWarp::Register() {
    AddHashEnum("Start", &mStart, "_start_time_event_,Start,cReleaseBall,cCatchBall,cTouchBase,cBeginWarp");
    AddHashEnum("End", &mEnd, "_end_time_event_,End,cReleaseBall,cCatchBall,cTouchBase,cEndWarp");
    AddHashEnum("Enter", &mEnter, "_enter_event_,Start,cBlend1,cBlend2,cBlend3,cBeginWarp");
    AddHashEnum("Target", &mTarget, "_target_event_,End,cReleaseBall,cCatchBall,cTouchBase,cEndWarp");
}

// Tears down the motion event tuning record.
cFudgePosRotWarp::~cFudgePosRotWarp() {
}

// Fits the animations just chosen to the point the player is asked to reach.
void cFudgePosRotWarp::Begin(cChoice* choice, cChooseContext* context) {
    cPlayer* player = context->GetPlayer();
    COORD3 target = player->GetPos93C();
    COORD3 position = player->mPosition;
    cAnimationNode* node = player->mNodes618[0];
    unsigned int kind = node->mKindId;
    Fit(target, choice, player, 1, kind, position, node->GetHeading());
}

// Works out how far to move the player over, along the way of the animation, for it to bring the
// limb of the target event to the target. A catch also bends the ball's path to the glove when the
// ball is near it by then. Only an animation that has no fit yet, and nothing before it, is fitted.
void cFudgePosRotWarp::Fit(const COORD3& target, cChoice* choice, cPlayer* player, int playing,
                           unsigned int kind, const COORD3& position, float heading) {
    // A height of -1000 is no point.
    if (target.y == -1000.0f)
        return;
    cAnimationNode* node = player->mNodes618[0];
    bool isFirst = true;
    float from = 0.0f;
    if (playing) {
        isFirst = node->GetPreviousAnimationKind() == 0;
        from = node->GetAnimationTime(0);
    } else if (kind == node->mKindId) {
        from = node->GetAnimationTime(0);
    } else {
        from = 0.0f;
    }
    if (!choice->mFit.mHasOffset && isFirst) {
        cAnimation* animation = choice->mAssets[0]->GetAsset()->GetAnimation();
        cAnimInfo* info = animation->GetAnimInfo();
        cAnimationEventList* events = &info->GetEvents();
        float frames = animation->GetFrameCount();
        float frame = from * (frames - 1.0f);
        choice->mFit.mOffsetStart = from;
        if (mStart && mStart != lbl_806242B0) {
            int index = events->FindEventType(mStart);
            if (index >= 0) {
                float part = events->GetEventTime(index) / frames;
                if (part > choice->mFit.mOffsetStart)
                    choice->mFit.mOffsetStart = part;
            }
        }
        choice->mFit.mOffsetEnd = 1.0f;
        if (mEnd && mEnd != lbl_806242B4) {
            int index = events->FindEventType(mEnd);
            if (index >= 0) {
                float part = events->GetEventTime(index) / frames;
                if (part < choice->mFit.mOffsetEnd)
                    choice->mFit.mOffsetEnd = part;
            }
        }
        float time = cAnimation::kEnd;
        int limb = cSkeletonNodes::sHips;
        if (mTarget && mTarget != lbl_806242B4) {
            int index = events->FindEventType(mTarget);
            if (index >= 0) {
                time = events->GetEventTime(index);
                limb = events->GetEvent(index)->GetTransformEvent()->GetTransformLimb();
            }
        }
        float enter = frame;
        if (mEnter != lbl_806242B0) {
            int index = events->FindEventType(mEnter);
            if (index >= 0) {
                float at = events->GetEventTime(index);
                if (at > enter)
                    enter = at;
            }
        }
        COORD3 reach;
        COORD3 hips;
        float angle;
        animation->GetNodePosition(player, limb, time, &reach, 0, 0);
        if (playing && mTarget == cCatchBall::TYPE_ID) {
            cBallActor* ball = player->mScene->mBall;
            float left = time - frame;
            left /= info->GetDataRate();
            float rate = player->mChooserValues.Get(kValue09);
            if (rate > 0.0f)
                left /= rate;
            COORD3 point = target;
            if (ball->GetPoseStateAtOffset(left) == BALL_IN_AIR) {
                COORD3 meeting = ball->GetPositionAfter(left);
                float far = 120.0f * 120.0f;
                float high = 60.0f;
                bool isNear = true;
                float above = meeting.y - point.y;
                if (above > high) {
                    isNear = false;
                } else {
                    float distance = LengthSquared(Subtract(meeting, point));
                    if (distance > far)
                        isNear = false;
                }
                if (isNear) {
                    point.y = reach.y * player->mModelScaleFactor;
                    ball->BendToCatch(point, 0, 0.0f, left, -1.0f);
                }
            }
        }
        animation->GetNodePosition(player, cSkeletonNodes::sHips, enter, &hips, &angle, 0);
        reach.x -= hips.x;
        reach.y = 0.0f;
        reach.z -= hips.z;
        if (player->IsLeftHanded()) {
            cSceneObject turn;
            turn.SetHeadingAngle(-angle);
            COORD3 turned;
            turn.TransformLocalPoint(&reach, &turned);
            reach.x = -turned.x;
            reach.y = turned.y;
            reach.z = turned.z;
        }
        EAGL::Transform placement;
        COORD3 scale = player->mScale;
        placement.BuildSRT(scale.x, scale.y, scale.z, 0.0f, heading * 57.295773f, 0.0f, position.x,
                           position.y, position.z);
        placement.Inverse();
        COORD3 local;
        placement.TransformPoint(target, local);
        choice->mFit.mOffset = Subtract(local, reach);
        choice->mFit.mOffset.y = 0.0f;
        if (playing && player->IsLeftHanded())
            choice->mFit.mOffset.x = -choice->mFit.mOffset.x;
        choice->mFit.mHasOffset = 1;
    }
}

// The same for a plan: fits its animations to the point it is to reach.
void cFudgePosRotWarp::SetTarget(cChooseContext* context, cChooseTarget* target) {
    COORD3 position = target->GetPosition();
    float heading = target->GetHeading();
    cPlayer* player = context->GetPlayer();
    Fit(target->mPositionA4, &target->mChoice, player, 0, target->mKindId, position, heading);
}

// Builds a fresh event-driven warp on the game's main heap.
cTunables* cFudgePosRotWarp::Create() {
    return new (cMemHeap::sMain) cFudgePosRotWarp;
}

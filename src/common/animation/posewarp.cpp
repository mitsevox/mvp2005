// Pose-warp tuning records. Retail vtables group the three sets of primary methods at
// 0x802A5658 through 0x802A6220, with the name and type queries at 0x802ACC64 through
// 0x802ACCA0. The original source path and its extent within animation_all are provisional.
#include "common/animation/posewarp.h"
#include "common/animation/chooser.h"

// The hashes of the three limb names, worked out at start-up: LeftFoot, RightFoot and RootBone.
static const unsigned int gLeftFootName = HashString("LeftFoot", 0);
static const unsigned int gRightFootName = HashString("RightFoot", 0);
static const unsigned int gRootBoneName = HashString("RootBone", 0);

const char* cLimbLockWarp::sName = "cLimbLockWarp";

// Limb locking starts enabled with no limb chosen or optional corrections enabled.
cLimbLockWarp::cLimbLockWarp() : cAnimationWarp(TYPE_ID) {
    mEnabled = true;
    mLimb = 0;
    mYWarp = false;
    mHeadingWarp = false;
    mUseCurrentStartEnd = false;
}

// Exposes the limb choice and the axes the lock is allowed to adjust.
void cLimbLockWarp::Register() {
    AddBool("enabled", &mEnabled, 0, "1");
    AddHashEnum("limb", &mLimb, "_please_select_,RootBone,LeftFoot,RightFoot");
    AddBool("use_current_start_end", &mUseCurrentStartEnd, 0, "0");
    AddBool("y_warp", &mYWarp, 0, "0");
    AddBool("heading_warp", &mHeadingWarp, 0, "0");
}

// Releases the limb-lock record through the common warp destructor.
cLimbLockWarp::~cLimbLockWarp() {
}

// Applies one of the player's pending heading steps when the lock is allowed to turn.
void cLimbLockWarp::Begin(cChoice*, cChooseContext* context) {
    if (mEnabled) {
        cPlayer* player = context->GetPlayer();
        if (mHeadingWarp && player->mInt95C < player->mInt958) {
            cAnimationNode* node = player->mNodes618[0];
            player->SetWrappedHeading(node->GetHeading() + player->mFloat954);
            ++player->mInt95C;
        }
    }
}

// Pulls the player a quarter of the way back to the spot each time the limb has moved off it.
void cLimbLockWarp::Apply(cWarpPlayback* playback, cChoice* choice, cChooseContext* context,
                          cWarpObject*)
{
    if (!mEnabled)
        return;
    cPlayer* player = context->GetPlayer();
    COORD3 spot = player->GetPos948();
    if (spot.y == -1000.0f)
        return;
    int active = 1;
    if (mUseCurrentStartEnd) {
        if (choice->mFit.mHasRate)
            active = playback->mFraction >= choice->mFit.mRateStart
                     && playback->mFraction <= choice->mFit.mRateEnd;
        else
            active = 0;
    }
    if (active) {
        COORD3 limb = gZeroCoord3;
        int found = 0;
        if (mLimb == gRightFootName) {
            if (player->mNodes618[0]->mUnk85C) {
                player->GetBodyPoints(0, 0, 0, &limb, 0, 0, 0, 0);
                found = 1;
            }
        } else if (mLimb == gRootBoneName) {
            limb = player->mPosition;
            found = 1;
        } else if (mLimb == gLeftFootName) {
            if (player->mNodes618[0]->mUnk85C) {
                player->GetBodyPoints(0, 0, &limb, 0, 0, 0, 0, 0);
                found = 1;
            }
        }
        if (found) {
            COORD3 way = Subtract(spot, limb);
            if (!mYWarp)
                way.y = 0.0f;
            player->SetPosition(Add(player->mPosition, Scale(way, 0.25f)));
        }
    }
}

// Makes a fresh limb-lock tuning record on the main heap.
cTunables* cLimbLockWarp::Create() {
    return new (cMemHeap::sMain) cLimbLockWarp;
}

const char* cHeadingWarp::sName = "cHeadingWarp";

// Heading adjustment starts enabled. Begin captures the starting pose from the player.
cHeadingWarp::cHeadingWarp() : cAnimationWarp(TYPE_ID) {
    mEnabled = true;
}

// Exposes the switch for adjusting heading during playback.
void cHeadingWarp::Register() {
    AddBool("enabled", &mEnabled, 0, "1");
}

// Releases the heading record through the common warp destructor.
cHeadingWarp::~cHeadingWarp() {
}

// Takes the next pending heading step, then records the pose at the start of playback.
void cHeadingWarp::Begin(cChoice*, cChooseContext* context) {
    if (mEnabled) {
        cPlayer* player = context->GetPlayer();
        if (player->mInt95C < player->mInt958) {
            cAnimationNode* node = player->mNodes618[0];
            player->SetWrappedHeading(node->GetHeading() + player->mFloat954);
            ++player->mInt95C;
        }
        mStartPosition = player->mPosition;
        mStartHeading = player->mNodes618[0]->GetHeading();
    }
}

// Takes the added turn back out of the player's course: turns the way covered in the frame, about
// where they stood when it began, by the frame's own turn less all the steps added so far.
void cHeadingWarp::Apply(cWarpPlayback*, cChoice*, cChooseContext* context, cWarpObject*)
{
    if (!mEnabled)
        return;
    cPlayer* player = context->GetPlayer();
    if (player->mInt95C < player->mInt958) {
        COORD4 way = MakePoint(Subtract(player->mPosition, mStartPosition), 1.0f);
        float turn = AngleBetween(player->mNodes618[0]->GetHeading(), mStartHeading);
        cSceneObject frame;
        frame.SetHeadingAngle(turn - player->mFloat954 * player->mInt95C);
        COORD4 moved;
        frame.TransformLocalPoint(&way, &moved);
        player->SetPosition(Add(mStartPosition, DropW(moved)));
    }
}

// Makes a fresh heading tuning record on the main heap.
cTunables* cHeadingWarp::Create() {
    return new (cMemHeap::sMain) cHeadingWarp;
}

const char* cTranslationWarp::sName = "cTranslationWarp";

// Translation adjustment starts enabled. Begin captures the starting position from the player.
cTranslationWarp::cTranslationWarp() : cAnimationWarp(TYPE_ID) {
    mEnabled = true;
}

// Exposes the switch for correcting player position during playback.
void cTranslationWarp::Register() {
    AddBool("enabled", &mEnabled, 0, "1");
}

// Releases the translation record through the common warp destructor.
cTranslationWarp::~cTranslationWarp() {
}

// Saves the initial player position as the origin for translation corrections.
void cTranslationWarp::Begin(cChoice*, cChooseContext* context) {
    if (mEnabled) {
        mStartPosition = context->GetPlayer()->mPosition;
    }
}

// Stretches what the player moved in this frame and adds the frame's share of the shift asked for.
void cTranslationWarp::Apply(cWarpPlayback*, cChoice*, cChooseContext* context, cWarpObject*)
{
    if (!mEnabled)
        return;
    cPlayer* player = context->GetPlayer();
    if (player->mInt978 < player->mInt974) {
        COORD3 way = Subtract(player->mPosition, mStartPosition);
        COORD3 shift = player->GetPos960();
        float across = player->mFloat96C;
        float along = player->mFloat970;
        way.x *= across;
        way.z *= along;
        player->SetPosition(Add(Add(mStartPosition, way), shift));
        player->mInt978++;
    }
}

// Makes a fresh translation tuning record on the main heap.
cTunables* cTranslationWarp::Create() {
    return new (cMemHeap::sMain) cTranslationWarp;
}

// Pose-warp tuning records. Retail vtables group the three sets of primary methods at
// 0x802A5658 through 0x802A6220, with the name and type queries at 0x802ACC64 through
// 0x802ACCA0. The original source path and its extent within animation_all are provisional.
#include "common/animation/posewarp.h"
#include "common/animation/chooser.h"

extern "C" const char lbl_805DBD58[];  // Shared "0" default for optional tuning switches.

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
    AddBool("use_current_start_end", &mUseCurrentStartEnd, 0, lbl_805DBD58);
    AddBool("y_warp", &mYWarp, 0, lbl_805DBD58);
    AddBool("heading_warp", &mHeadingWarp, 0, lbl_805DBD58);
}

// Releases the limb-lock record through the common warp destructor.
cLimbLockWarp::~cLimbLockWarp() {
}

// Applies one of the player's pending heading steps when the lock is allowed to turn.
void cLimbLockWarp::Begin(cWarpPlaybackState*, cChooseContext* context) {
    if (mEnabled) {
        cPlayer* player = context->GetPlayer();
        if (mHeadingWarp && player->mInt95C < player->mInt958) {
            cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
            player->Unk80244858(node->GetHeading() + player->mFloat954);
            ++player->mInt95C;
        }
    }
}

// Makes a fresh limb-lock tuning record on the main heap.
cTunables* cLimbLockWarp::Create() {
    return new (gMainHeap) cLimbLockWarp;
}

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
void cHeadingWarp::Begin(cWarpPlaybackState*, cChooseContext* context) {
    if (mEnabled) {
        cPlayer* player = context->GetPlayer();
        if (player->mInt95C < player->mInt958) {
            cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
            player->Unk80244858(node->GetHeading() + player->mFloat954);
            ++player->mInt95C;
        }
        mStartPosition = player->mPosition;
        mStartHeading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
    }
}

// Makes a fresh heading tuning record on the main heap.
cTunables* cHeadingWarp::Create() {
    return new (gMainHeap) cHeadingWarp;
}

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
void cTranslationWarp::Begin(cWarpPlaybackState*, cChooseContext* context) {
    if (mEnabled) {
        mStartPosition = context->GetPlayer()->mPosition;
    }
}

// Makes a fresh translation tuning record on the main heap.
cTunables* cTranslationWarp::Create() {
    return new (gMainHeap) cTranslationWarp;
}

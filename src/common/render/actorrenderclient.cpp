// actorrenderclient.cpp: what draws the actors: the players and the umpires, their shadows, the bats
// and the ball. See actorrenderclient.h. Built inside render_all.cpp; the file name is ours.
#include "common/render/actorrenderclient.h"

#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/debug/debugpages.h"
#include "common/render/native_render_api.h"
#include "common/script/scriptcommandcontext.h"
#include "eagl/skeleton.h"
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/warpslots.h"

// The skeleton of the actor that is being drawn.
EAGL::Transform EAGLAnimationBuffer[kPoseBoneCount] __attribute__((aligned(32)));

extern COORD4 GlobalDiffuse; // what a model's colours are multiplied by

int gMirroringOff = 0; // left-handed players look right-handed; the setting MirrorTest
// Whom the menus show (see SetMenuPlayer).
int gIsMenuPlayerNew = 0;
unsigned int gMenuPlayer = 0;
// A line of the debug menu.
bool gPoseToGlobalFirst = false;
int gClearSavedSkin = 1; // whether gSavedSkin holds nothing yet: until the first pose
// Counters that DrawHead moves on and nothing uses.
int gHeadTestFrames = 0;
int gHeadTestBone = 0;
// A line of the debug menu.
bool gDrawSoftBatterShadow = true;

// Lines of the debug menu: whether every player gets the thicker bones of one build, and which.
bool gOverrideBoneScaling;
int gBoneScalingIndex;

// How the skeleton holds the bones that a player's build makes thicker before that.
EAGL::Transform gSavedSkin[NUM_SCALED_BONES] __attribute__((aligned(32)));
int gIsSkinSaved[NUM_SCALED_BONES];

// Joins the model of the actor. Without a pose it draws something stiff, such as the ballpark.
cActorRenderClient::cActorRenderClient(int kind, cAnimActor* actor, void* owner, EAGL::Model* model,
                                       cWarpObject* pose)
    : cActorModelPart(&actor->mModel, kind)
{
    mActor = actor;
    mOwner = owner;
    mShown.SetModel(model);
    mPose = pose;
    mShownPose = 0;
    mIsShown = 1;
}

// Shows this model, and takes over the list of its groups.
void cActorRenderClient::SetModel(const RenderModelSnapshot& model)
{
    mShown = model;
}

// Shows this model.
void cActorRenderClient::SetModel(EAGL::Model* model)
{
    mShown.SetModel(model);
}

// The pose belongs to the actor.
cActorRenderClient::~cActorRenderClient()
{
    mPose = 0;
}

// Does nothing for any part.
void cActorRenderClient::Slot3()
{
}

// Whoever is still being made has no row in the database to take the build from.
void SetMenuPlayer(int isNew, unsigned int player)
{
    gIsMenuPlayerNew = isNew;
    gMenuPlayer = player;
}

// Bends the skeleton to the pose the player shows. All the players share one skeleton: the bones that this
// player's build changes are scaled in it, and put back afterwards.
void cActorRenderClient::UpdatePose()
{
    if (gClearSavedSkin) {
        for (int i = 0; i < NUM_SCALED_BONES; ++i)
            gIsSkinSaved[i] = 0;
        gClearSavedSkin = 0;
    }
    if (!mPose)
        return;
    float* pose = mPose->GetShownPose();
    mShownPose = pose;
    EAGL::Transform* bones = EAGLAnimationBuffer;
    if (pose && mPose->GetSkeleton()) {
        cPlayer* player = (cPlayer*)mActor;
        int profile;
        if (player->mSlot == kSlotUmpire) {
            profile = 0; // the place that no player has
        } else if (player->mScene->mMode == 1) { // the menus, where a player is made
            if (gIsMenuPlayerNew)
                profile = 1; // the place of the first created player
            else
                profile = gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, gMenuPlayer);
        } else {
            // The created players have the places 1 to 25, for the numbers 0 to 24. EA's slip: 25, which the
            // random players of one body type get, stays 25, so they are built like the last created player.
            int column = player->mAppearance.mBoneProfile;
            if (column < LAST_CREATED_BONE_PROFILE)
                profile = column + 1;
            else
                profile = column;
        }
        if (gOverrideBoneScaling)
            profile = gBoneScalingIndex;
        cAssetSkeletonCache::BoneProfile* build = gAssetManager->GetSkeletonCache()->GetBoneProfile(profile);
        EAGLAnim::Skeleton* skeleton = mPose->GetSkeleton();
        // A player far away is drawn without their build.
        int level = player->GetDrawnLevel();
        if (level != kFarthestModelLevel) {
            for (int i = 0; i < NUM_SCALED_BONES; ++i) {
                if (build->mIsScaled[i]) {
                    EAGL::Transform scale;
                    EAGL::Transform* boneScale = &scale;
                    boneScale->BuildScale(1.0f, build->mScales[i * 2], build->mScales[i * 2 + 1], 1.0f);
                    if (!gIsSkinSaved[i]) {
                        skeleton->GetBoneSkinTransform(gScaledNodes[i], &gSavedSkin[i]);
                        gIsSkinSaved[i] = 1;
                    }
                    skeleton->PostMultiplyBoneSkinTransform(gScaledNodes[i], *boneScale);
                }
            }
        }
        if (gPoseToGlobalFirst) {
            mPose->GetSkeleton()->PoseSQTToGlobal(pose, bones, 0);
            mPose->GetSkeleton()->PoseGlobalToSkin(bones, bones, 0);
        } else {
            mPose->GetSkeleton()->PoseSQTToSkin(pose, bones, 0);
        }
        if (level != kFarthestModelLevel) {
            for (int i = 0; i < NUM_SCALED_BONES; ++i) {
                if (build->mIsScaled[i])
                    skeleton->SetBoneSkinTransform(gScaledNodes[i], gSavedSkin[i]);
            }
        }
    }
    // The bat is where the hands hold it.
    bones[cSkeletonNodes::sBat] = bones[cSkeletonNodes::sLConstraint];
}

// The colour is the same for every model, so the model is not used.
void cActorRenderClient::SetDiffuse(EAGL::Model*, const COORD4& colour)
{
    GlobalDiffuse = colour;
}

// White without a pose and without a ballpark's shadow. A view of kind 1 would have it white too, but every
// view is made with kScreenView.
COORD4 cActorRenderClient::GetLight()
{
    COORD4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    if (!mPose)
        return white;
    cTPScene* scene = (cTPScene*)mOwner;
    if (scene->mDrawnLayer->mKind != 1) {
        EAGL::Model* model = GetModel();
        COORD4 plain;
        plain.x = plain.y = plain.z = plain.w = 1.0f;
        COORD4 colour;
        cShadowMap* map = scene->GetLightGeometry();
        if (map) {
            EAGL::Transform transform = *mActor->GetPose()->GetCachedTransform();
            COORD3 place;
            place.x = transform.m.m44[3][0];
            place.y = transform.m.m44[3][1];
            place.z = transform.m.m44[3][2];
            if (map) { // always
                if (map->GetColor(&place, &colour)) {
                    SetDiffuse(model, colour);
                    return colour;
                }
                SetDiffuse(model, plain);
                return plain;
            }
        } else {
            SetDiffuse(model, plain);
            return plain;
        }
    }
    return white;
}

// Draws the model where the actor is. A left-handed player is a right-handed one in a mirror.
void cActorRenderClient::Draw()
{
    if (mIsShown) {
        EAGL::Transform transform = *mActor->GetPose()->GetCachedTransform();
        if (mPose && mActor->IsTrackLeftHanded(1) && !gMirroringOff)
            transform.PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
        if (mShown.mModel)
            mShown.mModel->Draw(transform.m);
    }
}

// The model it shows, or 0.
EAGL::Model* cActorRenderClient::GetModel()
{
    return mShown.mModel;
}

// The same as Draw, but at another place.
void cActorRenderClient::Draw(const MATRIX4& place, int)
{
    if (mIsShown) {
        EAGL::Transform transform;
        transform.m = place;
        if (mPose && mActor->IsTrackLeftHanded(1) && !gMirroringOff)
            transform.PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
        if (mShown.mModel)
            mShown.mModel->Draw(transform.m);
    }
}

// The same as Draw. The number of the bone is not used, and the counters step through all the bones, a new
// one every 11 heads, for nothing: what is left of a search for the bone that is the head.
void cActorRenderClient::DrawHead(int)
{
    if (mIsShown) {
        EAGL::Transform transform = *mActor->GetPose()->GetCachedTransform();
        if (++gHeadTestFrames == 11) {
            gHeadTestFrames = 0;
            ++gHeadTestBone;
        }
        if (gHeadTestBone >= kPoseBoneCount)
            gHeadTestBone = 0;
        if (mPose && mActor->IsTrackLeftHanded(1) && !gMirroringOff)
            transform.PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
        if (mShown.mModel)
            mShown.mModel->Draw(transform.m);
    }
}

// Draws the shadow of a player: their model, pressed flat on the ground. The batter's is soft and has the
// bat in it whenever no live play is shown: more copies, a little larger and smaller, are drawn over it, each
// one weaker. In a live play the batter gets the plain shadow of everyone else, without the bat.
void cActorShadowRenderClient::DrawShadow(EAGL::Model* model, const MATRIX4& place, COORD3& position,
                                          cTPScene* scene, const COORD3& middle)
{
    if (!model)
        return;
    bool isSoft = true; // always
    cRenderManager* render = gRenderManager;
    EAGL::Model* batModel = 0;
    render->BeginShadow();
    cPlayer* player = (cPlayer*)mActor;
    cStadium* stadium = scene->mStadium;
    cBatActor* bat = scene->mBat;
    COORD3 batPosition = gZeroCoord3;
    if (bat->mDrawnPlayer == player) {
        batModel = ((cActorRenderClient*)bat->mModel.FindPart(kPartBatShadow))->GetModel();
        const EAGL::Transform& batPlace = bat->mDrawnTransform;
        // EA's bug: this is the last column of the matrix, not the place in its last row, so it is always 0.
        batPosition.x = batPlace.m.m44[0][3];
        batPosition.y = batPlace.m.m44[1][3];
        batPosition.z = batPlace.m.m44[2][3];
    }
    MATRIX4 projection;
    MATRIX4 batProjection;
    int lightCount = 1;
    COORD3 lights[4];
    if (!stadium) {
        // Without a ballpark there are four made-up lights.
        lightCount = 4;
        lights[0].x = 5000.0f;
        lights[0].y = 7500.0f;
        lights[0].z = 3000.0f;
        lights[1].x = -1000.0f;
        lights[1].y = 1000.0f;
        lights[1].z = -1000.0f;
        lights[2].x = 1000.0f;
        lights[2].y = 1000.0f;
        lights[2].z = -1000.0f;
        lights[3].x = -1000.0f;
        lights[3].y = 1000.0f;
        lights[3].z = 1000.0f;
    } else {
        lights[0] = stadium->GetLightPosition();
        lights[1] = lights[2] = lights[3] = gZeroCoord3;
    }
    if (player->mShownSlot == kSlotBatter)
        position.y = MAX(position.y, 0.0f);
    if (player->mShownSlot == kSlotBatter && !scene->IsLivePlayShown()) {
        COORD4 saved = gShadowColour;
        // How many copies are larger than the shadow and how many are smaller.
        int outer = 2;
        int inner = 0;
        if (!isSoft)
            outer = 1;
        else
            inner = 1;
        if (!gDrawSoftBatterShadow) {
            outer = 0;
            inner = 0;
        }
        float outerStep = 1.0f / (outer + 1);
        float innerStep = 1.0f / (inner + 1);
        // The size and the weight of each copy: two larger, one smaller, and three that are never drawn.
        COORD3 scales[6] = {
            { 1.05f, 1.01f, 1.05f }, { 1.075f, 1.015f, 1.075f }, { 0.95f, 0.995f, 0.95f },
            { 1.1f, 1.025f, 1.1f },  { 1.125f, 1.03f, 1.125f },  { 0.9f, 0.99f, 0.9f }
        };
        float shares[6] = {
            1.0f - outerStep,        1.0f - 2.0f * outerStep, 1.0f - innerStep,
            1.0f - 3.0f * outerStep, 1.0f - 4.0f * outerStep, 1.0f - 2.0f * innerStep
        };
        for (int i = 0; i < lightCount; ++i) {
            BuildShadowMatrix(lights[i], projection, position.y + 0.5f);
            BuildShadowMatrix(lights[i], batProjection, batPosition.y + 0.5f);
            EAGL::Transform shadow;
            shadow.m = place;
            EAGL::Transform batShadow;
            if (bat) // it was read above without a test
                batShadow = bat->mDrawnTransform;
            shadow.AppendMatrix(&projection);
            batShadow.AppendMatrix(&batProjection);
            model->Draw(shadow.m);
            if (batModel)
                batModel->Draw(batShadow.m);
            for (int j = 0; j < outer + inner; ++j) {
                // Scaled about the middle of the player.
                shadow.m = place;
                shadow.AppendTranslate(-(position.x + middle.x), -(position.y + middle.y),
                                       -(position.z + middle.z));
                shadow.AppendScale(scales[j].x, scales[j].y, scales[j].z, 1.0f);
                shadow.AppendTranslate(position.x + middle.x, position.y + middle.y,
                                       position.z + middle.z);
                shadow.AppendMatrix(&projection);
                if (batModel) {
                    batShadow = bat->mDrawnTransform;
                    batShadow.AppendTranslate(-(position.x + middle.x), -(position.y + middle.y),
                                              -(position.z + middle.z));
                    batShadow.AppendScale(scales[j].x, scales[j].y, scales[j].z, 1.0f);
                    batShadow.AppendTranslate(position.x + middle.x, position.y + middle.y,
                                              position.z + middle.z);
                    batShadow.AppendMatrix(&batProjection);
                }
                COORD4 colour = saved;
                colour.w *= shares[j];
                SetShadowColour(colour);
                model->Draw(shadow.m);
                if (batModel)
                    batModel->Draw(batShadow.m);
            }
        }
        SetShadowColour(saved);
    } else {
        for (int i = 0; i < lightCount; ++i) {
            BuildShadowMatrix(lights[i], projection, position.y + 0.5f);
            EAGL::Transform shadow;
            shadow.m = place;
            shadow.AppendMatrix(&projection);
            model->Draw(shadow.m);
        }
    }
    render->EndShadow();
}

// Draws the shadow, except where a player is made in the menus. It is left out for a player far away when the
// camera is too low to see it, but never for the pitcher or while a script plays.
void cActorShadowRenderClient::Draw()
{
    cTPScene* scene = mActor->GetScene();
    if (scene->mMode == 1 || !mShown.mModel)
        return;
    bool isOffMound = !((cPlayer*)mActor)->mIsNearMound;
    EAGL::Transform transform = *mActor->GetPose()->GetCachedTransform();
    if (mPose && mActor->IsTrackLeftHanded(1) && !gMirroringOff)
        transform.PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
    COORD3 position = mActor->GetPose()->GetPosition();
    COORD3 middle = gZeroCoord3;
    middle.y = transform.m.m44[1][1] * 36.0f;
    if (!isOffMound)
        position.y = 0.0f; // cPlayer::DrawMoundShadow draws the player's shadow on the mound itself
    COORD3 camera = mActor->GetScene()->mDrawnLayer->mCameraView->GetPosition();
    const float ratio = 0.004f;
    cPresentationView* layer = scene->GetLayer(cSceneBase::kMainLayer);
    if (!layer || !layer->mCamera)
        return;
    // No shadow is left out with the batting camera in which left and right change places.
    if (!layer->mCamera->IsPitcherView() && ((cPlayer*)mActor)->mShownSlot != kSlotPitcher
        && ((cPlayer*)mActor)->GetShownLevel(-1) == kFarthestModelLevel) {
        cScriptPlayback* playback = scene->GetLayerPlayback(cSceneBase::kMainLayer);
        if (playback && !playback->GetPlaybackActive()) {
            // The camera is lower than about a sixteenth of the distance.
            float dx = camera.x - position.x;
            float dz = camera.z - position.z;
            if ((dx * dx + dz * dz) * ratio > camera.y * camera.y)
                return;
        }
    }
    DrawShadow(mShown.mModel, transform.m, position, scene, middle);
}

// A point moves along the line from the light through it, until it is at the height.
void BuildShadowMatrix(const COORD3& light, MATRIX4& matrix, float height)
{
    float y = light.y;
    float d = -height;
    float scale = 1.0f / (y + d);
    matrix.m44[0][0] = (y + d) * scale;
    matrix.m44[0][1] = 0.0f;
    matrix.m44[0][2] = 0.0f;
    matrix.m44[0][3] = 0.0f;
    matrix.m44[1][0] = light.x * -scale;
    matrix.m44[1][1] = (y + d - light.y) * scale;
    matrix.m44[1][2] = light.z * -scale;
    matrix.m44[1][3] = -scale;
    matrix.m44[2][0] = 0.0f;
    matrix.m44[2][1] = 0.0f;
    matrix.m44[2][2] = 1.0f;
    matrix.m44[2][3] = 0.0f;
    matrix.m44[3][0] = light.x * -d * scale;
    matrix.m44[3][1] = light.y * -d * scale;
    matrix.m44[3][2] = light.z * -d * scale;
    matrix.m44[3][3] = y * scale;
}

// It gets its model from the player.
cActorShadowRenderClient::cActorShadowRenderClient(int kind, cAnimActor* actor, void* owner,
                                                   cWarpObject* pose)
    : cActorRenderClient(kind, actor, owner, 0, pose), mUnk198(0)
{
}

// Frees the array that nothing makes.
cActorShadowRenderClient::~cActorShadowRenderClient()
{
    if (mUnk198) {
        delete[] mUnk198;
        mUnk198 = 0;
    }
}

// Finds the groups of the model that have these names.
void RenderModelSnapshot::BindGroups(const char* const* names, int count, int usesChains)
{
    mGroupSlots.Reset();
    mGroupSlots.Bind(mModel, names, count, usesChains);
}

// Each value is two halfwords, and the number goes in the first.
void RenderModelSnapshot::SetComputationIndex(int index)
{
    for (VariableIterator variable = mFirst2; variable != mEnd2; ++variable) {
        void* value;
        int count = 0;
        if (variable->GetModifiableValue(value, count)) {
            for (int i = 0; i < count; ++i)
                ((short*)value)[i * 2] = index;
        }
    }
}

// A bat is stiff.
void cBatRenderClient::UpdatePose()
{
}

// Draws the bat in the hands of the player who holds it, or where it lies. Two of the cheats make it twice
// or half as thick.
void cBatRenderClient::Draw()
{
    cBatActor* bat = (cBatActor*)mActor;
    cPlayer* holder = bat->mDrawnPlayer;
    if (holder) {
        EAGL::Transform transform = bat->mDrawnTransform;
        if (holder->mBigBatCheat)
            transform.PrependScale(1.0f, 2.0f, 2.0f, 1.0f);
        else if (holder->HasBreakBatCheat())
            transform.PrependScale(1.0f, 0.5f, 0.5f, 1.0f);
        mShown.mModel->Draw(transform.m);
    } else {
        EAGL::Transform* place = bat->GetPose()->GetCachedTransform();
        mShown.mModel->Draw(place->m);
    }
}

// The bat gives it a model each time it is drawn.
cBatRenderClient::cBatRenderClient(int kind, cAnimActor* actor, void* owner)
    : cActorRenderClient(kind, actor, owner, 0, 0)
{
}

// Nothing of its own to free.
cBatRenderClient::~cBatRenderClient()
{
}

// The bat gives it its model.
cBatShadowRenderClient::cBatShadowRenderClient(int kind, cAnimActor* actor, void* owner)
    : cActorRenderClient(kind, actor, owner, 0, 0)
{
}

// Nothing of its own to free.
cBatShadowRenderClient::~cBatShadowRenderClient()
{
}

// Draws the shadow of a bat that lies on its own. One that is held has no shadow but the one that is part of
// the batter's (see above).
void cBatShadowRenderClient::Draw()
{
    cBatActor* bat = (cBatActor*)mActor;
    cTPScene* scene = bat->GetScene();
    cPlayer* holder = bat->mDrawnPlayer;
    if (scene->mMode == 1)
        return;
    EAGL::Transform transform;
    if (holder) {
        transform = bat->mDrawnTransform; // and no more is done with it
    } else {
        transform = *bat->GetPose()->GetCachedTransform();
        COORD3 position = mActor->GetPose()->GetPosition();
        cStadium* stadium = scene->mStadium;
        position.y = stadium->GetHeight(position);
        DrawShadow(mShown.mModel, transform.m, position, scene);
    }
}

// A bat is stiff.
void cBatShadowRenderClient::UpdatePose()
{
}

// The shadow falls half an inch above the ground at height 0, whatever the height of the bat's place is.
void cBatShadowRenderClient::DrawShadow(EAGL::Model* model, const MATRIX4& place, const COORD3&,
                                        cTPScene* scene)
{
    if (!model)
        return;
    cRenderManager* render = gRenderManager;
    render->BeginShadow();
    cStadium* stadium = scene->mStadium;
    MATRIX4 projection;
    EAGL::Transform shadow;
    shadow.m = place;
    BuildShadowMatrix(stadium->GetLightPosition(), projection, 0.5f);
    shadow.AppendMatrix(&projection);
    model->Draw(shadow.m);
    render->EndShadow();
}

// A ball is stiff.
void cBallRenderClient::UpdatePose()
{
}

// Draws the ball in the hand of the player being drawn, or where it is.
void cBallRenderClient::Draw()
{
    cBallActor* ball = (cBallActor*)mActor;
    if (ball->mDrawingPlayer) {
        EAGL::Transform transform = ball->mShownTransform;
        mShown.mModel->Draw(transform.m);
    } else {
        EAGL::Transform* place = ball->GetPose()->GetCachedTransform();
        mShown.mModel->Draw(place->m);
    }
}

// Whoever makes it gives it the model.
cBallRenderClient::cBallRenderClient(int kind, cAnimActor* actor, void* owner)
    : cActorRenderClient(kind, actor, owner, 0, 0)
{
}

// Nothing of its own to free.
cBallRenderClient::~cBallRenderClient()
{
}

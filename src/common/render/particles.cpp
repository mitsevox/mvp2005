// particles.cpp: dust, smoke and fireworks. See particles.h. Built inside render_all.cpp; the file
// name is ours.
#include "common/animation/animclientregistry.h"
#include "common/render/particles.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "common/clamp.h"
#include "common/deleteandclear.h"
#include "eagl/tar.h"
#include "eagl/viewport.h"
#include "common/render/native_render_api.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The render method's first input. It is not used.
int gFxParameters[4] = {0, 0, 0, 0};
// The words that Register gives for each choice, with commas between them: the types of emitter, the
// textures, the blends, and whether an effect starts again.
const char* gFxEmitterWords = "Default (Movement)),Simplified,Cloned,";
const char* gFxTextureWords =
    "blbs,brst,ddit,ddus,flar,smkl,smks,spkt,sprk,tral,txt1,txt2,txt3,txt4,txt5,txt6,";
// The names of the effects' records, in the order of eParticleEffect.
const char* gFxNames[NUM_FX] = {
    "fx_persistent", "fx_homerun_fireworks_01", "fx_homerun_fireworks_02", "fx_homerun_fireworks_03",
    "fx_eog_fireworks_01", "fx_eog_ws_fireworks_01", "fx_eog_ws_fireworks_02", "fx_eog_ws_fireworks_03",
    "fx_eog_ws_fireworks_04", "fx_fireworks_05", "fx_fireworks_06", "fx_dustslide", "fx_dustslide2",
    "fx_dustslide3", "fx_explode", "fx_hit", "fx_test_system"
};
const char* gFxBlendWords = "Additive Z,Additive No Z,Alpha Z,Alpha No Z,";
const char* gFxRestartWords = "Emit Once,Loop,";

// Numbers from -1 to 1. Each emitter starts at a place of its own in the list.
enum {
    NUM_RANDOMS = 1024
};
extern float lbl_806E10E4[NUM_RANDOMS];

// The tangents of -89, -87, -85 degrees and so on up to 89.
enum {
    NUM_TANGENTS = 90
};
float gTangents[NUM_TANGENTS] = {
    -57.29004f, -19.08113f, -11.43006f, -8.144347f, -6.313756f, -5.144556f, -4.331476f, -3.73205f,
    -3.270853f, -2.904211f, -2.60509f, -2.355853f, -2.144507f, -1.96261f, -1.804048f, -1.664279f,
    -1.539865f, -1.428148f, -1.327045f, -1.234897f, -1.150369f, -1.072369f, -1.0f, -0.932515f, -0.869287f,
    -0.809784f, -0.753554f, -0.700208f, -0.649408f, -0.600861f, -0.554309f, -0.509525f, -0.466308f,
    -0.424475f, -0.383864f, -0.344328f, -0.305731f, -0.267949f, -0.230868f, -0.19438f, -0.158384f,
    -0.122785f, -0.087489f, -0.052408f, -0.017455f, 0.017455f, 0.052408f, 0.087489f, 0.122785f, 0.158384f,
    0.19438f, 0.230868f, 0.267949f, 0.305731f, 0.344328f, 0.383864f, 0.424475f, 0.466308f, 0.509525f,
    0.554309f, 0.600861f, 0.649408f, 0.700208f, 0.753554f, 0.809784f, 0.869287f, 0.932515f, 1.0f,
    1.072369f, 1.150369f, 1.234897f, 1.327045f, 1.428148f, 1.539865f, 1.664279f, 1.804048f, 1.96261f,
    2.144507f, 2.355853f, 2.60509f, 2.904211f, 3.270853f, 3.73205f, 4.331476f, 5.144556f, 6.313756f,
    8.144347f, 11.43006f, 19.08113f, 57.29003f
};
// Three switches for the particles. Nothing sets the first one, the second one is set for each view,
// and the third one is in the debug menu.
int gHideParticles = 0;
extern int gShowParticles;
extern bool gDrawParticles;
// The corners of a particle's picture, from its middle.
COORD2 gParticleCorners[4] = {{0.5f, 0.5f}, {-0.5f, 0.5f}, {-0.5f, -0.5f}, {0.5f, -0.5f}};

// Makes room for the vertices and works out the sines and cosines.
cParticleBuffer::cParticleBuffer(int capacity)
    : mCoordinates(0), mTextureCoordinates(0), mColours(0), mCapacity(capacity), mCount(0), mTexture(0),
      mBlend(PARTICLE_BLEND_NONE)
{
    int vertices = capacity * VERTICES;
    mCoordinates = new COORD3[vertices];
    mTextureCoordinates = new COORD2[vertices];
    mColours = new EAGL::Colour[vertices];
    float step = 360.0f / NUM_ANGLES;
    for (int i = 0; i < NUM_ANGLES; ++i) {
        mSinesCosines[i * 2] = sinf(step * i * (3.14159265358979323846f / 180.0f));
        mSinesCosines[i * 2 + 1] = cosf(step * i * (3.14159265358979323846f / 180.0f));
    }
}

// Frees the vertices.
cParticleBuffer::~cParticleBuffer()
{
    if (mCoordinates) {
        delete[] mCoordinates;
        mCoordinates = 0;
    }
    if (mTextureCoordinates) {
        delete[] mTextureCoordinates;
        mTextureCoordinates = 0;
    }
    if (mColours) {
        delete[] mColours;
        mColours = 0;
    }
    mCount = 0;
}

// Only the texture and the state change later.
void cParticleBuffer::SetUp(EAGL::TAR* texture)
{
    mDrawArray.SetGeoPrim(&mGeoPrim);
    Lock();
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Parameters", gFxParameters, sizeof(int), 1);
    mDrawArray.SetVar("Coordinates", mCoordinates, sizeof(COORD3), mCapacity * VERTICES);
    mDrawArray.SetVar("UV", mTextureCoordinates, sizeof(COORD2), mCapacity * VERTICES);
    mDrawArray.SetVar("Colours", mColours, sizeof(EAGL::Colour), mCapacity * VERTICES);
    mState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mState.SetShading(EAGL::S_GOURAUD);
    mState.SetCullEnable(false);
    mState.SetTextureEnable(true);
    mState.SetTransparencyMethod(EAGL::TM_ALPHA);
    mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    mState.SetAlphaTestEnable(false);
    mDrawArray.SetVar("State", &mState, 0, -1);
    mDrawArray.SetVar("MVMatrix", (void*)EAGL::ViewPort::gpModelViewMatrix, sizeof(MATRIX4), 1);
    mDrawArray.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mDrawArray.SetVar("Texture", texture, 0, -1);
    mTexture = texture;
    Unlock();
}

// The vertices can change after this.
void cParticleBuffer::Lock()
{
    mDrawArray.Lock();
}

// The vertices are ready to draw.
void cParticleBuffer::Unlock()
{
    mDrawArray.Unlock();
}

// The edge of the picture is repeated outside it, because the picture turns.
void cParticleBuffer::SetTexture(EAGL::TAR* texture)
{
    if (texture && mTexture != texture) {
        Lock();
        mTexture = texture;
        texture->SetClampMode(EAGL::CM_CLAMP);
        mCount = 0;
        mDrawArray.SetVar("Texture", texture, 0, -1);
        Unlock();
    }
}

// Draws the particles without hiding what is drawn after them.
void cParticleBuffer::Draw(int clear)
{
    if (mCount > 0) {
        cRenderManager* renderManager = gRenderManager;
        renderManager->DisableDepthWrites();
        mDrawArray.Draw(mCount * VERTICES);
        renderManager->EnableDepthWrites();
    }
    if (clear)
        mCount = 0;
}

// Fire and sparks add to the picture. Smoke and dust cover it.
void cParticleBuffer::SetBlend(int blend)
{
    if (blend != mBlend) {
        // Particles of the old blend that wait to be drawn are lost.
        if (mCount > 0)
            mCount = 0;
        Lock();
        mState.SetDepthTestMethod(EAGL::DTM_LESS);
        switch (blend) {
        case PARTICLE_ADDITIVE_Z:
            mState.EXTENSION_OBJ.SetZWritesEnable(true);
            mState.SetAlphaBlendMode(EAGL::ABM_ADD);
            break;
        case PARTICLE_ADDITIVE_NO_Z:
            mState.EXTENSION_OBJ.SetZWritesEnable(false);
            mState.SetAlphaBlendMode(EAGL::ABM_ADD);
            break;
        case PARTICLE_ALPHA_Z:
            mState.EXTENSION_OBJ.SetZWritesEnable(true);
            mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
            break;
        case PARTICLE_ALPHA_NO_Z:
            mState.EXTENSION_OBJ.SetZWritesEnable(false);
            mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
            break;
        }
        Unlock();
        mBlend = blend;
    }
}

// The square stays as it is and only the picture on it turns.
void cParticleBuffer::Add(const COORD3* place, const COORD3* up, const COORD3* side,
                          float size, const cFloatColor* colour, float angle, const COORD2* textureCorners)
{
    if (mCount < mCapacity) {
        Lock();
        EAGL::Colour* colours = &mColours[mCount * VERTICES];
        int index = ROUND(angle * 255.0f) % NUM_ANGLES;
        index = (unsigned char)index * 2;
        float sine = mSinesCosines[index];
        float cosine = mSinesCosines[index + 1];
        COORD3* point = &mCoordinates[mCount * VERTICES];
        COORD2* uv = &mTextureCoordinates[mCount * VERTICES];
        point[0].x = place->x + size * (side->x + up->x);
        point[0].y = place->y + size * (side->y + up->y);
        point[0].z = place->z + size * (side->z + up->z);
        point[1].x = place->x + size * (-side->x + up->x);
        point[1].y = place->y + size * (-side->y + up->y);
        point[1].z = place->z + size * (-side->z + up->z);
        point[2].x = place->x + size * (-side->x - up->x);
        point[2].y = place->y + size * (-side->y - up->y);
        point[2].z = place->z + size * (-side->z - up->z);
        point[3].x = point[0].x;
        point[3].y = point[0].y;
        point[3].z = point[0].z;
        point[4].x = place->x + size * (side->x - up->x);
        point[4].y = place->y + size * (side->y - up->y);
        point[4].z = place->z + size * (side->z - up->z);
        point[5].x = point[2].x;
        point[5].y = point[2].y;
        point[5].z = point[2].z;
        uv[0].x = cosine * textureCorners[0].x + -sine * textureCorners[0].y + 0.5f;
        uv[0].y = sine * textureCorners[0].x + cosine * textureCorners[0].y + 0.5f;
        uv[1].x = cosine * textureCorners[1].x + -sine * textureCorners[1].y + 0.5f;
        uv[1].y = sine * textureCorners[1].x + cosine * textureCorners[1].y + 0.5f;
        uv[2].x = cosine * textureCorners[2].x + -sine * textureCorners[2].y + 0.5f;
        uv[2].y = sine * textureCorners[2].x + cosine * textureCorners[2].y + 0.5f;
        uv[3].x = uv[0].x;
        uv[3].y = uv[0].y;
        uv[4].x = cosine * textureCorners[3].x + -sine * textureCorners[3].y + 0.5f;
        uv[4].y = sine * textureCorners[3].x + cosine * textureCorners[3].y + 0.5f;
        uv[5].x = uv[2].x;
        uv[5].y = uv[2].y;
        colours[0].c = colours[1].c = colours[2].c = colours[3].c = colours[4].c = colours[5].c =
            colour->PackRgba();
        ++mCount;
        Unlock();
    }
}

// Only the places are worked out again. The rest is copied.
void cParticleBuffer::Clone(const COORD3* from, const COORD3* to, const int* count)
{
    if (mCount + *count < mCapacity) {
        Lock();
        const COORD3* source = mCoordinates;
        COORD3* point = &mCoordinates[mCount * VERTICES];
        const COORD2* sourceUv = mTextureCoordinates;
        COORD2* uv = &mTextureCoordinates[mCount * VERTICES];
        const EAGL::Colour* sourceColours = mColours;
        COORD3 way;
        // The zeros are not used: all three are set next.
        COORD3 difference = { 0.0f };
        difference.x = to->x - from->x;
        difference.y = to->y - from->y;
        difference.z = to->z - from->z;
        way = difference;
        EAGL::Colour* colours = &mColours[mCount * VERTICES];
        int vertices = *count * VERTICES;
        for (int i = 0; i < *count; ++i) {
            point[0].x = source[0].x + way.x;
            point[0].y = source[0].y + way.y;
            point[0].z = source[0].z + way.z;
            point[1].x = source[1].x + way.x;
            point[1].y = source[1].y + way.y;
            point[1].z = source[1].z + way.z;
            point[2].x = source[2].x + way.x;
            point[2].y = source[2].y + way.y;
            point[2].z = source[2].z + way.z;
            point[3].x = point[0].x;
            point[3].y = point[0].y;
            point[3].z = point[0].z;
            point[4].x = source[4].x + way.x;
            point[4].y = source[4].y + way.y;
            point[4].z = source[4].z + way.z;
            point[5].x = point[2].x;
            point[5].y = point[2].y;
            point[5].z = point[2].z;
            point += VERTICES;
            source += VERTICES;
        }
        MEM_copy(uv, sourceUv, vertices * sizeof(COORD2));
        MEM_copy(colours, sourceColours, vertices * sizeof(EAGL::Colour));
        mCount += *count;
        Unlock();
    }
}

// Two colours, black and clear.
cParticleColours::cParticleColours()
{
    mNumColours = 2;
    mMiddle = 0.5f;
    MEM_clear(mColours, sizeof(mColours));
}

// With two colours there is no middle.
void cParticleColours::SetMiddle(float middle)
{
    mMiddle = middle;
    if (mNumColours > 2 && mMiddle > 0.0f && mMiddle < 1.0f) {
        mBeforeScale = 1.0f / mMiddle;
        mAfterScale = 1.0f / (1.0f - mMiddle);
    }
}

// An emitter that sends out nothing.
cParticleEmitter::cParticleEmitter() : cTunables(0xD99143B6)
{
    mBlend = PARTICLE_ADDITIVE_Z;
    mTexture = 0;
    mTextureName = 0;
    mType = PARTICLE_EMITTER_DEFAULT;
    mMeshCount = 0;
    mFirstRandom = 0;
    mSpread = 0.0f;
    mAccelerationY = 0.0f;
    mStartSize = 0.0f;
    mEndSize = 0.0f;
    mEmissionRate = 0.0f;
    mDuration = 0.0f;
    mLife.mVariance = 0.0f;
    mLife.mValue = 0.0f;
    for (int i = 0; i < MAX_MESHES; ++i)
        mMeshes[i] = gZeroCoord3;
    mVelocity.mVariance = 0.0f;
    mVelocity.mValue = 0.0f;
    mAngle.mVariance = 0.0f;
    mAngle.mValue = 0.0f;
    mSpin.mVariance = 0.0f;
    mSpin.mValue = 0.0f;
    mDirection = gZeroCoord3;
}

// The texture is the emitter's own.
cParticleEmitter::~cParticleEmitter()
{
    ReleaseTexture();
}

// Finds the texture's name in the list. The names have four letters each, so the comma tells where the
// next one starts.
void cParticleEmitter::LoadTexture()
{
    cAssetManager* assetManager = lbl_8061E978;
    ReleaseTexture();
    if (assetManager && assetManager->HasStadiumShapes()) {
        int name = mTextureName;
        int length = strlen(gFxTextureWords);
        int place = 0;
        char shapeName[] = "NONE";
        for (int i = 0; i < length; ++i) {
            if (gFxTextureWords[i] == ',') {
                ++place;
            } else if (place == name) {
                strncpy(shapeName, &gFxTextureWords[i], 4);
                SHAPE* shape = assetManager->FindStadiumShape(shapeName);
                if (shape)
                    mTexture = new EAGL::TAR(shape);
                break;
            }
        }
    }
    mFirstRandom = rand() % NUM_RANDOMS;
}

// The next load makes it again.
void cParticleEmitter::ReleaseTexture()
{
    DELETE_AND_CLEAR(mTexture);
}

// The members, under EA's names.
void cParticleEmitter::Register()
{
    SetTag("emt");
    BeginGroup("Common");
    AddEnum("EmitterType", &mType, gFxEmitterWords);
    AddEnum("GeoPrimStateType", &mBlend, gFxBlendWords);
    AddEnum("Texture", &mTextureName, gFxTextureWords);
    AddFloat("ParticleLife", &mLife.mValue, "0,25,0.1", 0);
    AddFloat("ParticleLifeVar", &mLife.mVariance, "0,25,0.1", 0);
    AddFloat("StartSize", &mStartSize, "0,300,5", 0);
    AddFloat("EndSize", &mEndSize, "0,300,0", 0);
    AddFloat("EmissionRate", &mEmissionRate, "0,2000,1", 0);
    AddFloat("EmitterDuration", &mDuration, "-1,25,0.1", 0);
    AddFloat("DirX", &mDirection.x, "-1,1,0.01", 0);
    AddFloat("DirY", &mDirection.y, "-1,1,0.01", 0);
    AddFloat("DirZ", &mDirection.z, "-1,1,0.01", 0);
    AddFloat("Velocity", &mVelocity.mValue, 0, 0);
    EndGroup("Common");
    BeginGroup("Movement");
    AddFloat("Spread", &mSpread, "0,180,5", 0);
    AddFloat("VelocityVariance", &mVelocity.mVariance, "0,1000,0.5", 0);
    AddFloat("AccelerationY", &mAccelerationY, "-1000,1000,10", 0);
    AddFloat("Angle", &mAngle.mValue, "0,360,5", 0);
    AddFloat("AngleVar", &mAngle.mVariance, "0,360,5", 0);
    AddFloat("Spin", &mSpin.mValue, "-3600,3600,10", 0);
    AddFloat("SpinVar", &mSpin.mVariance, "-3600,3600,10", 0);
    EndGroup("Movement");
    BeginGroup("Cloned");
    AddInt("MeshCount", &mMeshCount, "0,6,1", 0);
    for (int i = 0; i < MAX_MESHES; ++i) {
        char group[32];
        char name[32];
        sprintf(group, "Mesh%i", i + 1);
        BeginGroup(group);
        sprintf(name, "X%i", i + 1);
        AddFloat(name, &mMeshes[i].x, "-6000,6000,0.01", 0);
        sprintf(name, "Y%i", i + 1);
        AddFloat(name, &mMeshes[i].y, "0,6000,0.01", 0);
        sprintf(name, "Z%i", i + 1);
        AddFloat(name, &mMeshes[i].z, "-6000,6000,0.01", 0);
        EndGroup(group);
    }
    EndGroup("Cloned");
}

// Supplies a new emitter record to the tuning registry.
cTunables* cParticleEmitter::Create()
{
    return new (gMainHeap) cParticleEmitter;
}

// The emitter stops sooner when it would send out too many particles.
void cParticleEmitter::Slot8(unsigned int nameHash)
{
    float total = mEmissionRate * mDuration;
    float maximum = MAX_PARTICLES;
    if (total >= maximum)
        mDuration = maximum / mEmissionRate;
    LoadTexture();
}

// Resolves an emitter record by the hash of its name.
cParticleEmitter* cParticleEmitter::Find(unsigned int nameHash)
{
    return (cParticleEmitter*)cTunablesList::Get()->Find(0xD99143B6, nameHash, 0);
}

// The same place in the list always gives the same number.
float cParticleEmitter::GetRandom(const cParticleRange* range, int* index)
{
    return range->mValue + range->mVariance * GetRandom(index);
}

// Takes the number and goes on to the next one, round the list.
inline float cParticleEmitter::GetRandom(int* index)
{
    return lbl_806E10E4[(*index)++ & (NUM_RANDOMS - 1)];
}

// An effect with no emitters.
cFxSystem::cFxSystem()
    : cTunables(0x77F3B9AB), mIsActive(0), mLooping(0), mStartTime(0.0f), mEndTime(0.0f), mVelocity(0.0f),
      mFriction(0.0f), mNumEmitters(0), mStrength(1.0f)
{
}

// The emitters belong to the list of tuning records.
cFxSystem::~cFxSystem()
{
}

// An emitter whose record is missing is left out.
void cFxSystem::LoadEmitters()
{
    for (int i = 0; i < mNumEmitters; ++i) {
        cParticleEmitter* emitter = cParticleEmitter::Find(mEmitters[i].mName);
        mEmitters[i].mEmitter = emitter;
        if (emitter)
            emitter->LoadTexture();
    }
}

// Frees the emitters' textures.
void cFxSystem::ReleaseEmitters()
{
    for (int i = 0; i < mNumEmitters; ++i) {
        cParticleEmitter* emitter = cParticleEmitter::Find(mEmitters[i].mName);
        if (emitter)
            emitter->ReleaseTexture();
    }
}

// The members, under EA's names.
void cFxSystem::Register()
{
    char group[32];
    char name[32];
    SetTag("fxs");
    BeginGroup("Movement");
    AddFloat("Velocity", &mVelocity, 0, 0);
    AddFloat("Friction", &mFriction, 0, 0);
    EndGroup("Movement");
    BeginGroup("Emitters");
    sprintf(name, "0,%i,1", MAX_EMITTERS);
    AddInt("NumEmitters", &mNumEmitters, name, 0);
    AddEnum("Looping", &mLooping, gFxRestartWords);
    for (int i = 0; i < MAX_EMITTERS; ++i) {
        sprintf(group, "Emitter%i", i + 1);
        BeginGroup(group);
        sprintf(name, "EmitterName%i", i + 1);
        cFxEmitter* emitter = &mEmitters[i];
        AddHash(name, &emitter->mName, "cParticleEmitter");
        sprintf(name, "Time%i", i + 1);
        AddFloat(name, &emitter->mTime, "0,25,0.1", 0);
        sprintf(name, "LocX%i", i + 1);
        AddFloat(name, &emitter->mPlace.x, "-6000,6000,0.01", 0);
        sprintf(name, "LocY%i", i + 1);
        AddFloat(name, &emitter->mPlace.y, "0,6000,0.01", 0);
        sprintf(name, "LocZ%i", i + 1);
        AddFloat(name, &emitter->mPlace.z, "-6000,6000,0.01", 0);
        sprintf(name, "NumColours_%i", i + 1);
        AddInt(name, &emitter->mColours.mNumColours, "2,3,1", 0);
        sprintf(name, "RGB1_%i", i + 1);
        AddColor(name, emitter->mColours.mColours[0].GetRgbPointer());
        sprintf(name, "Alpha1_%i", i + 1);
        AddFloat(name, emitter->mColours.mColours[0].GetAlphaPointer(), "0,1,0.01", 0);
        sprintf(name, "RGB2_%i", i + 1);
        AddColor(name, emitter->mColours.mColours[1].GetRgbPointer());
        sprintf(name, "Alpha2_%i", i + 1);
        AddFloat(name, emitter->mColours.mColours[1].GetAlphaPointer(), "0,1,0.01", 0);
        sprintf(name, "Time_%i", i + 1);
        AddFloat(name, &emitter->mColours.mMiddle, "0.01,0.99,0.01", 0);
        sprintf(name, "RGB3_%i", i + 1);
        AddColor(name, emitter->mColours.mColours[2].GetRgbPointer());
        sprintf(name, "Alpha3_%i", i + 1);
        AddFloat(name, emitter->mColours.mColours[2].GetAlphaPointer(), "0,1,0.01", 0);
        EndGroup(group);
    }
    EndGroup("Emitters");
}

// Supplies a new system record to the tuning registry.
cTunables* cFxSystem::Create()
{
    return new (gMainHeap) cFxSystem;
}

// What a record that is loaded again takes over from the one before it.
void cFxSystem::CopyOwnedDataTo(cTunables* destination)
{
    if (destination && GetTypeId() == destination->GetTypeId()) {
        cFxSystem* system = (cFxSystem*)destination;
        system->mIsActive = mIsActive;
        system->mStartTime = mStartTime;
        system->mEndTime = mEndTime;
        system->mStrength = mStrength;
    }
}

// The colours of the records are half as bright as the ones that are shown.
void cFxSystem::Slot8(unsigned int nameHash)
{
    for (int i = 0; i < mNumEmitters; ++i) {
        if (mEmitters[i].mColours.mNumColours > 2)
            mEmitters[i].mColours.SetMiddle(mEmitters[i].mColours.mMiddle);
        for (int j = 0; j < mEmitters[i].mColours.mNumColours; ++j) {
            COORD4 colour = mEmitters[i].mColours.mColours[j].GetColor();
            colour.x *= 2.0f;
            colour.y *= 2.0f;
            colour.z *= 2.0f;
            mEmitters[i].mColours.mColours[j] = cFloatColor(colour, 1.0f);
        }
    }
    LoadEmitters();
}

// Resolves a system record by the hash of its name.
cFxSystem* cFxSystem::Find(unsigned int nameHash)
{
    return (cFxSystem*)cTunablesList::Get()->Find(0x77F3B9AB, nameHash, 0);
}

// The time is that of the first scene.
void cFxSystem::Start()
{
    cTPScene* scene = (cTPScene*)GetRegisteredAnimOwner(1);
    mIsActive = 1;
    mStartTime = scene->GetFrameTime();
    mEndTime = mStartTime;
}

// An endless effect makes all its emitters endless.
void cFxSystem::SetEndTime(int isEndless)
{
    for (int i = 0; i < mNumEmitters; ++i) {
        cParticleEmitter* emitter = mEmitters[i].mEmitter;
        if (emitter) {
            if (isEndless || emitter->mDuration < 0.0f) {
                emitter->mDuration = -1.0f;
                mEndTime = -1.0f;
            } else {
                float end = mStartTime + mEmitters[i].mTime + emitter->mDuration + emitter->mLife.mValue;
                if (end > mEndTime)
                    mEndTime = end;
            }
        }
    }
}

// The direction is kept in the emitters' records, so effects that share an emitter share it.
void cFxSystem::SetPlace(const COORD3* place, const COORD3* direction)
{
    for (int i = 0; i < mNumEmitters; ++i) {
        if (mEmitters[i].mEmitter)
            mEmitters[i].mEmitter->mDirection = *direction;
        mEmitters[i].mPlace = *place;
    }
}

// Loads the effects.
cParticleManager::cParticleManager(cTPScene* scene) : cAnimClient(6, scene), mBuffer(MAX_PARTICLES)
{
    for (int i = 0; i < NUM_FX; ++i)
        mSystems[i] = 0;
    Initialize();
    mBuffer.SetUp(0);
    SetName("ParticleManager");
}

// The effects are not going on until they are started.
void cParticleManager::Initialize()
{
    for (int i = 0; i < NUM_RANDOMS; ++i)
        lbl_806E10E4[i] = rand() % 10000 / 5000.0f - 1.0f;
    for (int i = 0; i < NUM_FX; ++i) {
        cFxSystem* system = mSystems[i];
        if (system) {
            system->mStartTime = 0.0f;
            system->mEndTime = 0.0f;
        }
    }
    LoadSystems();
}

// A new game starts with no effects.
void cParticleManager::Reset()
{
    Initialize();
}

// The records stay loaded.
cParticleManager::~cParticleManager()
{
    ReleaseSystems();
}

// Players sliding one after the other each get dust of their own this way.
void cParticleManager::Start(int effect, const COORD3* place, const COORD3* direction, int tries,
                             float strength)
{
    cFxSystem* system = mSystems[effect];
    if (system && !system->mIsActive) {
        system->Start();
        system->SetEndTime(0);
        system->SetPlace(place, direction);
        system->mStrength = strength;
    } else if (tries > 0 && effect < NUM_FX) {
        Start(effect + 1, place, direction, tries - 1, strength);
    }
}

// An effect that is going on is left alone.
void cParticleManager::Start(int effect)
{
    cFxSystem* system = mSystems[effect];
    if (system && !system->mIsActive) {
        system->Start();
        system->SetEndTime(0);
    }
}

// Finds out which effects are going on. One that loops starts again at its end.
void cParticleManager::ClientSlot5()
{
    float time = ((cTPScene*)mOwner)->GetFrameTime();
    for (int i = 0; i < NUM_FX; ++i) {
        cFxSystem* system = mSystems[i];
        if (system) {
            system->mIsActive = 1;
            if (system->mEndTime < 0.0f) {
                if (!system->HasEndlessEmitter())
                    system->mEndTime = time;
            } else if (system->mEndTime < time || system->mStartTime > time) {
                system->mIsActive = 0;
                if (system->mLooping) {
                    system->Start();
                    system->SetEndTime(0);
                }
            }
        }
    }
}

// Draws all the particles, then the parts of the ballpark that one can see through. No particle is
// kept from one picture to the next: the time says which ones there are and how old they are, and the
// list of random numbers says how each one differs, so a replay shows the same ones as the game did.
void cParticleManager::Update()
{
    cPresentationView* layer = ((cTPScene*)mOwner)->mDrawnLayer;
    if (gHideParticles || !gShowParticles || !gDrawParticles
        || layer->mKind != cPresentationView::kScreenView) {
        EAGL::Transform facing;
        ((cTPScene*)mOwner)->mDrawnLayer->mCameraView->CopyFacingTransform(&facing);
        cTPScene* scene = (cTPScene*)mOwner;
        gRenderManager->DisableDepthWrites();
        scene->mStadium->DrawCamAligned(facing);
        gRenderManager->EnableDepthWrites();
        scene->mStadium->DrawUserAligned(facing);
        scene->mStadium->DrawNet();
        return;
    }
    COORD3 ahead, up, side;
    cCameraView* camera = layer->mCameraView;
    camera->CopyViewAxes(&ahead, &up, &side);
    COORD3 position = camera->GetPosition();
    COORD3 target = Add(position, ahead);
    camera->BuildHeadingPlane(&up, &side, &target);
    mBuffer.Clear();
    float time = ((cTPScene*)mOwner)->GetTime();
    for (int i = 0; i < NUM_FX; ++i) {
        cFxSystem* system = mSystems[i];
        if (system && system->mIsActive && system->mStrength > 0.0f) {
            for (int j = 0; j < system->mNumEmitters; ++j) {
                cParticleEmitter* emitter = system->mEmitters[j].mEmitter;
                if (!emitter)
                    continue;
                float start = system->mStartTime + system->mEmitters[j].mTime;
                float elapsed = time - start;
                float interval = 1.0f / emitter->mEmissionRate;
                // How many particles an endless emitter has sent out.
                int number = 0;
                cFloatColor colour;
                float oldest = 0.0f;
                float firstBirth = 0.0f;
                float lastBirth = 0.0f;
                float end = 0.0f;
                // How many of them can be on the screen.
                int count;
                bool isEndless;
                if (emitter->mDuration < 0.0f) {
                    // Only the last ones can still be there.
                    number = ROUND(elapsed * emitter->mEmissionRate);
                    count = ROUND(emitter->mEmissionRate
                                  * (emitter->mLife.mValue + emitter->mLife.mVariance));
                    count = MIN(count, MAX_PARTICLES);
                    oldest = (number - count) * interval + start;
                    isEndless = true;
                } else {
                    if (time < start)
                        continue;
                    firstBirth = start;
                    lastBirth = start + emitter->mDuration;
                    count = ROUND((lastBirth - firstBirth) * emitter->mEmissionRate);
                    count = MIN(count, MAX_PARTICLES);
                    end = count * interval + firstBirth;
                    isEndless = false;
                }
                unsigned int meshes = 1;
                mBuffer.SetBlend(emitter->mBlend);
                mBuffer.SetTexture(emitter->mTexture);
                if (emitter->mType == PARTICLE_EMITTER_CLONED)
                    meshes = emitter->mMeshCount;
                // A particle that was sent out at another time than these is not shown.
                float from = start;
                float to = time;
                if (emitter->mDuration != -1.0f)
                    to = start + emitter->mDuration;
                // A cloned emitter works out its particles for the first of its places, and copies
                // them to the others.
                int cloneCount = 0;
                for (unsigned int k = 0; k < meshes; ++k) {
                    if (k == 1)
                        cloneCount = mBuffer.GetCount();
                    // Only a cloned emitter has a second place, so the test for its type adds nothing.
                    if (k && emitter->mType == PARTICLE_EMITTER_CLONED) {
                        mBuffer.Clone(&emitter->mMeshes[0], &emitter->mMeshes[k], &cloneCount);
                    } else {
                        float birth = time;
                        if (!isEndless)
                            birth = end;
                        for (int n = 0; n < count + 1; ++n) {
                            float age = 0.0f;
                            // A particle finds the same random numbers in every picture.
                            int random = emitter->mFirstRandom + (j + 1) * (k + 1) * (number - count + n + 1);
                            if (isEndless) {
                                age = birth - oldest;
                                float born = time - age;
                                if (born < from || born > to) {
                                    birth -= interval;
                                    continue;
                                }
                            } else {
                                if (birth < firstBirth)
                                    break;
                                if (birth > lastBirth) {
                                    birth -= interval;
                                    continue;
                                }
                                age = time - birth;
                            }
                            float life = age / emitter->GetRandom(&emitter->mLife, &random);
                            if (life < 0.0f || life > 1.0f) {
                                birth -= interval;
                                continue;
                            }
                            // How far the whole effect has moved since it started.
                            COORD3 moved = gZeroCoord3;
                            if (system->mVelocity != 0.0f) {
                                float t = time - age - system->mStartTime;
                                if (t != 0.0f) {
                                    COORD3 direction = emitter->mDirection;
                                    float distance = t * (system->mFriction * t + system->mVelocity);
                                    direction = Normalize(direction);
                                    moved = Scale(direction, distance);
                                }
                            }
                            COORD3 place;
                            if (emitter->mType != PARTICLE_EMITTER_CLONED) {
                                place = Add(moved, system->mEmitters[j].mPlace);
                            } else {
                                place.x = moved.x + system->mEmitters[j].mPlace.x + emitter->mMeshes[k].x;
                                place.y = moved.y + system->mEmitters[j].mPlace.y + emitter->mMeshes[k].y;
                                place.z = moved.z + system->mEmitters[j].mPlace.z + emitter->mMeshes[k].z;
                            }
                            if (emitter->mType != PARTICLE_EMITTER_SIMPLIFIED && age != 0.0f) {
                                // Two random angles from the emitter's direction. The table has every
                                // second degree, so the angles are really twice as large, and 45 stands
                                // for a right angle. A larger one goes the other way up.
                                float pitch = emitter->GetRandom(&random) * emitter->mSpread;
                                bool isFlipped = false;
                                if (pitch > 45.0f) {
                                    isFlipped = true;
                                    pitch = 90.0f - pitch;
                                } else if (pitch < -45.0f) {
                                    isFlipped = true;
                                    pitch = -90.0f - pitch;
                                }
                                float heading = emitter->GetRandom(&random) * emitter->mSpread;
                                // This makes the angles below 0 all 0, so the last test never holds and
                                // the particles spread to one side only.
                                heading = CLAMP(heading, 0.0f, 90.0f);
                                if (heading > 45.0f) {
                                    isFlipped = !isFlipped;
                                    heading = 90.0f - heading;
                                } else if (heading < -45.0f) {
                                    isFlipped = !isFlipped;
                                    heading = -90.0f - heading;
                                }
                                int x = ROUND(pitch + 44.4f);
                                int z = ROUND(heading + 44.4f);
                                x = CLAMP(x, 0, NUM_TANGENTS - 1);
                                z = CLAMP(z, 0, NUM_TANGENTS - 1);
                                COORD3 direction;
                                direction.x = emitter->mDirection.x + gTangents[x];
                                direction.y = emitter->mDirection.y * (isFlipped ? -1.0f : 1.0f);
                                direction.z = emitter->mDirection.z + gTangents[z];
                                direction = Normalize(direction);
                                place.x += direction.x * age
                                           * emitter->GetRandom(&emitter->mVelocity, &random);
                                place.y += age
                                           * (direction.y * emitter->GetRandom(&emitter->mVelocity, &random)
                                              + emitter->mAccelerationY * age * 0.5f);
                                place.z += direction.z * age
                                           * emitter->GetRandom(&emitter->mVelocity, &random);
                            }
                            float size = (1.0f - life) * emitter->mStartSize + life * emitter->mEndSize;
                            float part = life;
                            int first = 0;
                            if (system->mEmitters[j].mColours.mNumColours == 3) {
                                if (life < system->mEmitters[j].mColours.mMiddle) {
                                    part *= system->mEmitters[j].mColours.mBeforeScale;
                                } else {
                                    first = 1;
                                    part = (part - system->mEmitters[j].mColours.mMiddle) *
                                           system->mEmitters[j].mColours.mAfterScale;
                                }
                            }
                            colour.Lerp(part, system->mEmitters[j].mColours.mColours[first],
                                        system->mEmitters[j].mColours.mColours[first + 1]);
                            if (system->mStrength < 1.0f)
                                colour.ScaleAlpha(system->mStrength);
                            // The record has degrees, but this divides them as if they were radians.
                            float angle = (emitter->GetRandom(&emitter->mAngle, &random) +
                                           emitter->GetRandom(&emitter->mSpin, &random) * age) /
                                              (2.0f * 3.14159265358979323846f) + 0.5f;
                            mBuffer.Add(&place, &up, &side, size, &colour, angle, gParticleCorners);
                            birth -= interval;
                        }
                    }
                }
                mBuffer.Draw(1);
            }
        }
    }
    EAGL::Transform facing;
    ((cTPScene*)mOwner)->mDrawnLayer->mCameraView->CopyFacingTransform(&facing);
    cTPScene* scene = (cTPScene*)mOwner;
    gRenderManager->DisableDepthWrites();
    scene->mStadium->DrawCamAligned(facing);
    gRenderManager->EnableDepthWrites();
    scene->mStadium->DrawUserAligned(facing);
    scene->mStadium->DrawNet();
}

// Saves whether each effect is going on.
int cParticleManager::SavePose(unsigned int** stream)
{
    unsigned int* out = *stream;
    int** active = (int**)&out;
    for (int i = 0; i < NUM_FX; ++i) {
        if (mSystems[i])
            *(*active)++ = mSystems[i]->mIsActive;
    }
    *stream = out;
    return 1;
}

// The track has nothing to show.
void cParticleManager::ClearTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = 0;
    state->mTo = 0;
    state->mWeight = 0.0f;
}

// Keeps the two samples the track is between.
void cParticleManager::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = from;
    state->mTo = to;
    state->mWeight = weight;
}

// The track shows what track 1 does.
void cParticleManager::CopyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    *state = mTracks[1];
}

// An effect is shown when it is going on in either of the track's samples.
void cParticleManager::ApplyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    const unsigned int* from = state->mFrom;
    const unsigned int* to = state->mTo;
    const int* fromActive = (const int*)from;
    const int* toActive = (const int*)to;
    for (int i = 0; i < NUM_FX; ++i) {
        if (mSystems[i])
            mSystems[i]->mIsActive = 0;
    }
    if (from && to) {
        for (int i = 0; i < NUM_FX; ++i) {
            if (mSystems[i]) {
                mSystems[i]->mIsActive = *fromActive || *toActive;
                ++fromActive;
                ++toActive;
            }
        }
    }
}

// The first effect goes on all the time.
void cParticleManager::LoadSystems()
{
    cFxSystem* system;
    for (int i = 0; i < NUM_FX; ++i) {
        mSystems[i] = cFxSystem::Find(HashString(gFxNames[i], 0));
        system = mSystems[i];
        if (system)
            system->LoadEmitters();
    }
    system = mSystems[FX_PERSISTENT];
    if (system) {
        system->Start();
        system->SetEndTime(1);
    }
}

// Frees the effects' textures.
void cParticleManager::ReleaseSystems()
{
    for (int i = 0; i < NUM_FX; ++i) {
        cFxSystem* system = cFxSystem::Find(HashString(gFxNames[i], 0));
        if (system)
            system->ReleaseEmitters();
    }
}

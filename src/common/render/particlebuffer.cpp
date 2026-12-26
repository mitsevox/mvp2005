// particlebuffer.cpp: the squares that show the particles. See particlebuffer.h. Built inside
// render_all.cpp; the file name is ours.
#include "common/render/particlebuffer.h"

#include "common/render/native_render_api.h"
#include "eagl/tar.h"
#include "eagl/viewport.h"
#include "realcore/realmem.h"

#include <string.h>

// The render method's first input. It is not used.
int gFxParameters[4] = {0, 0, 0, 0};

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

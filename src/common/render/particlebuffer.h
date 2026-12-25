// particlebuffer.h: the squares that show the particles of an emitter (particles.h), collected here until
// they are drawn. The file name is ours.
#ifndef PARTICLEBUFFER_H
#define PARTICLEBUFFER_H

#include "eagl/singledraw.h"
#include "eagl/state.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "rendermethods/Texture.h"

// How particles go over what is behind them, and whether they hide what is drawn after them.
enum eParticleBlend {
    PARTICLE_ADDITIVE_Z,
    PARTICLE_ADDITIVE_NO_Z,
    PARTICLE_ALPHA_Z,
    PARTICLE_ALPHA_NO_Z,
    PARTICLE_BLEND_NONE
};

// The particles of one emitter as squares to draw.
class cParticleBuffer {
public:
    cParticleBuffer(int capacity);
    virtual ~cParticleBuffer();
    // Tells the draw array where the vertices are.
    void SetUp(EAGL::TAR* texture);
    void Lock();
    void Unlock();
    // Changing the texture or the blend throws away the particles that were not drawn.
    void SetTexture(EAGL::TAR* texture);
    void SetBlend(int blend);
    void Clear() { mCount = 0; }
    int GetCount() const { return mCount; }
    // Adds one particle. up and side are the directions of its sides. angle turns its picture, with 1
    // for a full circle.
    void Add(const COORD3* place, const COORD3* up, const COORD3* side, float size,
             const cFloatColor* colour, float angle, const COORD2* textureCorners);
    // Adds the first particles again, moved by the way from one point to another.
    void Clone(const COORD3* from, const COORD3* to, const int* count);
    void Draw(int clear);

private:
    enum {
        VERTICES = 6, // two triangles
        NUM_ANGLES = 256
    };

    COORD3* mCoordinates;              // 0x000
    COORD2* mTextureCoordinates;       // 0x004
    EAGL::Colour* mColours;            // 0x008
    GeoPrim_Texture mGeoPrim;          // 0x00C
    int mCapacity;                     // 0x04C
    int mCount;                        // 0x050
    EAGL::GeoPrimState mState;         // 0x054
    EAGL::TAR* mTexture;               // 0x090
    EAGL::DrawArray mDrawArray;        // 0x094
    int mBlend;                        // 0x0D0 eParticleBlend
    float mSinesCosines[NUM_ANGLES * 2]; // 0x0D4 the sine of each angle, then its cosine
};

#endif

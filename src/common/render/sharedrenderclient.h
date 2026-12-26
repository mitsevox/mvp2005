// sharedrenderclient.h: the client that collects textured quads placed in the world and draws them
// together, such as the pitching target. There is one for the whole game. Names are ours
// (evidence.tsv).
#ifndef SHAREDRENDERCLIENT_H
#define SHAREDRENDERCLIENT_H

#include "common/animation/animactor.h"
#include "eagl/singledraw.h"
#include "eagl/state.h"
#include "realcore/realmath.h"
#include "rendermethods/Texture.h"
#include "common/render/renderquad.h"

class cSharedRenderClient : public cAnimClient {
public:
    cSharedRenderClient(int capacity);
    virtual ~cSharedRenderClient();
    virtual void UpdateFrame() {}
    virtual void Update() {}
    // Draws the quads of a scene.
    virtual void Draw(void* scene);

    // Adds a quad to draw. textureArea is the corner of the texture to start at, then the width and
    // height of the part to show, all in fractions. A quad that there is no room for is left out.
    void AddQuad(EAGL::TAR* texture, COORD4 textureArea, COORD3 a, COORD3 b, COORD3 c, COORD3 d,
                 EAGL::Colour colour);
    // Forgets every quad of a group.
    void RemoveGroup(int group);

private:
    enum {
        VERTICES = 6,        // two triangles
        GROUPS_PER_SCENE = 5 // the first scene has the groups from 0 and the second those from 5
    };

    // Tells the draw array where the vertices are.
    void SetUp();
    // Adds a quad's two triangles to the vertices.
    void AddToBatch(const cRenderQuad* quad);
    void DrawBatch(EAGL::TAR* texture);

    int mBatchCount;                // 0x24 how many quads the vertices hold

public:
    int mGroup;                     // 0x28 the group that new quads belong to; 5 to 9 for the second scene

private:
    float (*mCoordinates)[3];       // 0x2C
    float (*mTextureCoordinates)[2]; // 0x30
    unsigned int* mColours;         // 0x34
    GeoPrim_Texture mGeoPrim;       // 0x38
    EAGL::GeoPrimState mState;      // 0x78
    EAGL::DrawArray mDrawArray;     // 0xB4
    int mCapacity;                  // 0xF0
    int mNumQuads;                  // 0xF4
    cRenderQuad* mQuads;            // 0xF8
};

extern cSharedRenderClient* gSharedRenderClient;

extern "C" void EnsureSharedRenderClient();
extern "C" void ReleaseSharedRenderClient();

#endif

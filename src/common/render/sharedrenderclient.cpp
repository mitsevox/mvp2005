// sharedrenderclient.cpp: draws textured quads placed in the world. See sharedrenderclient.h. Built
// inside render_all.cpp; the file name is ours.
#include "common/animation/animclientregistry.h"
#include "common/render/sharedrenderclient.h"

#include "eagl/viewport.h"
#include "common/render/native_render_api.h"

cSharedRenderClient* gSharedRenderClient = 0;
// The render method's first input. It is not used.
int gSharedClientParameters[4] = {0, 0, 0, 0};
// Whether the debug menu stops these quads from being drawn.
extern bool gHideFlatPictures;

// Makes room for this many quads.
cSharedRenderClient::cSharedRenderClient(int capacity) : cAnimClient(19, 0)
{
    gSharedRenderClient = this;
    mGroup = 0;
    mCapacity = capacity;
    mQuads = new ((cMemHeap*)0) cRenderQuad[capacity];
    mNumQuads = 0;
    mBatchCount = 0;
    mCoordinates = new ((cMemHeap*)0) float[capacity * VERTICES][3];
    mTextureCoordinates = new ((cMemHeap*)0) float[capacity * VERTICES][2];
    mColours = new ((cMemHeap*)0) unsigned int[capacity * VERTICES];
    mNumQuads = 0;
    SetUp();
}

// Frees the quads and the vertices.
cSharedRenderClient::~cSharedRenderClient()
{
    if (mQuads) {
        delete[] mQuads;
        mQuads = 0;
    }
    delete[] mCoordinates;
    delete[] mTextureCoordinates;
    delete[] mColours;
    gSharedRenderClient = 0;
}

// The last quad takes the place of each one that is removed.
void cSharedRenderClient::RemoveGroup(int group)
{
    int i = 0;
    while (i < mNumQuads) {
        cRenderQuad* quad = &mQuads[i];
        if (quad->mGroup == group)
            *quad = mQuads[--mNumQuads];
        else
            ++i;
    }
}

// Allocates the shared client on first use.
extern "C" void EnsureSharedRenderClient()
{
    if (!gSharedRenderClient) {
        gSharedRenderClient = new ((cMemHeap*)0) cSharedRenderClient(93);
    }
}

// Destroys the shared client and clears its published slot.
extern "C" void ReleaseSharedRenderClient()
{
    if (gSharedRenderClient) {
        delete gSharedRenderClient;
        gSharedRenderClient = 0;
    }
}

// The draw array keeps where each input is. Only the texture changes from one batch to the next. It is
// told that there are 1200 vertices, which is more than the lists have: the game's one client has 93
// quads, so 558. A batch never draws more than there are.
void cSharedRenderClient::SetUp()
{
    mDrawArray.SetGeoPrim(&mGeoPrim);
    mDrawArray.Lock();
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Parameters", gSharedClientParameters, sizeof(int), 1);
    mDrawArray.SetVar("Coordinates", mCoordinates, sizeof(COORD3), 1200);
    mDrawArray.SetVar("UV", mTextureCoordinates, sizeof(COORD2), 1200);
    mDrawArray.SetVar("Colours", mColours, sizeof(EAGL::Colour), 1200);
    mState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mState.SetShading(EAGL::S_GOURAUD);
    mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    mState.SetCullEnable(false);
    mState.SetTextureEnable(true);
    mState.SetTransparencyMethod(EAGL::TM_ALPHA);
    mDrawArray.SetVar("State", &mState, sizeof(EAGL::GeoPrimState), 1);
    mDrawArray.SetVar("MVMatrix", (void*)EAGL::ViewPort::gpModelViewMatrix, sizeof(MATRIX4), 1);
    mDrawArray.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mDrawArray.Unlock();
    for (int i = 0; i < mCapacity; ++i) {
        for (int j = 0; j < cRenderQuad::CORNERS; ++j) {
            mQuads[i].mPoints[j].z = 0.0f;
            mQuads[i].mPoints[j].w = 1.0f;
            mQuads[i].mTexturePoints[j].z = 1.0f;
            mQuads[i].mTexturePoints[j].w = 1.0f;
        }
    }
    // The constructor has done this twice already.
    mNumQuads = 0;
}

// The corners go round the quad, but the texture's go from left to right and then down.
void cSharedRenderClient::AddQuad(EAGL::TAR* texture, COORD4 textureArea, COORD3 a, COORD3 b,
                                  COORD3 c, COORD3 d, EAGL::Colour colour)
{
    if (mNumQuads < mCapacity) {
        textureArea.z += textureArea.x;
        textureArea.w += textureArea.y;
        cRenderQuad* quad = &mQuads[mNumQuads];
        quad->mPoints[0] = MakeCoords(a.x, a.y, a.z, 1.0f);
        quad->mPoints[1] = MakeCoords(b.x, b.y, b.z, 1.0f);
        quad->mPoints[2] = MakeCoords(c.x, c.y, c.z, 1.0f);
        quad->mPoints[3] = MakeCoords(d.x, d.y, d.z, 1.0f);
        quad->mTexturePoints[0] = MakeCoords(textureArea.x, textureArea.y, 1.0f, 1.0f);
        quad->mTexturePoints[1] = MakeCoords(textureArea.z, textureArea.y, 1.0f, 1.0f);
        quad->mTexturePoints[2] = MakeCoords(textureArea.x, textureArea.w, 1.0f, 1.0f);
        quad->mTexturePoints[3] = MakeCoords(textureArea.z, textureArea.w, 1.0f, 1.0f);
        quad->mTexture = texture;
        quad->mColour = colour;
        quad->mGroup = mGroup;
        ++mNumQuads;
    }
}

// Quads that follow each other with the same texture are drawn together. Only the scene's first group
// is removed afterwards.
void cSharedRenderClient::Draw(void* scene)
{
    if (gHideFlatPictures) {
        mNumQuads = 0;
        return;
    }
    int first = 0;
    int last = GROUPS_PER_SCENE - 1;
    int remove = 0;
    if (FindAnimOwnerSlot(scene) - 1 > 0) {
        first = GROUPS_PER_SCENE;
        last = GROUPS_PER_SCENE * 2 - 1;
        remove = GROUPS_PER_SCENE;
    }
    cRenderManager* renderManager = gRenderManager;
    renderManager->DisableDepthWrites();
    int left = mNumQuads;
    cRenderQuad* quad = mQuads;
    EAGL::TAR* texture = quad->mTexture;
    while (left > 0) {
        while (left > 0 && texture == quad->mTexture) {
            if (quad->mGroup >= first && quad->mGroup <= last) {
                AddToBatch(quad);
                ++mBatchCount;
            }
            ++quad;
            --left;
        }
        if (mBatchCount) {
            DrawBatch(texture);
            mBatchCount = 0;
        }
        if (left > 0)
            texture = quad->mTexture;
    }
    renderManager->EnableDepthWrites();
    gSharedRenderClient->RemoveGroup(remove);
}

// The triangles are a, b, d and a, d, c.
void cSharedRenderClient::AddToBatch(const cRenderQuad* quad)
{
    int vertex = mBatchCount * VERTICES;
    mCoordinates[vertex][0] = quad->mPoints[0].x;
    mCoordinates[vertex][1] = quad->mPoints[0].y;
    mCoordinates[vertex][2] = quad->mPoints[0].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[0].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[0].y;
    mColours[vertex] = quad->mColour.c;
    ++vertex;
    mCoordinates[vertex][0] = quad->mPoints[1].x;
    mCoordinates[vertex][1] = quad->mPoints[1].y;
    mCoordinates[vertex][2] = quad->mPoints[1].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[1].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[1].y;
    mColours[vertex] = quad->mColour.c;
    ++vertex;
    mCoordinates[vertex][0] = quad->mPoints[3].x;
    mCoordinates[vertex][1] = quad->mPoints[3].y;
    mCoordinates[vertex][2] = quad->mPoints[3].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[3].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[3].y;
    mColours[vertex] = quad->mColour.c;
    ++vertex;
    mCoordinates[vertex][0] = quad->mPoints[0].x;
    mCoordinates[vertex][1] = quad->mPoints[0].y;
    mCoordinates[vertex][2] = quad->mPoints[0].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[0].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[0].y;
    mColours[vertex] = quad->mColour.c;
    ++vertex;
    mCoordinates[vertex][0] = quad->mPoints[3].x;
    mCoordinates[vertex][1] = quad->mPoints[3].y;
    mCoordinates[vertex][2] = quad->mPoints[3].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[3].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[3].y;
    mColours[vertex] = quad->mColour.c;
    ++vertex;
    mCoordinates[vertex][0] = quad->mPoints[2].x;
    mCoordinates[vertex][1] = quad->mPoints[2].y;
    mCoordinates[vertex][2] = quad->mPoints[2].z;
    mTextureCoordinates[vertex][0] = quad->mTexturePoints[2].x;
    mTextureCoordinates[vertex][1] = quad->mTexturePoints[2].y;
    mColours[vertex] = quad->mColour.c;
}

// Draws the quads that the vertices hold, with one texture.
void cSharedRenderClient::DrawBatch(EAGL::TAR* texture)
{
    mDrawArray.Lock();
    mDrawArray.SetVar("Texture", texture, sizeof(EAGL::TAR), -1);
    mDrawArray.Unlock();
    mDrawArray.Draw(mBatchCount * VERTICES);
}

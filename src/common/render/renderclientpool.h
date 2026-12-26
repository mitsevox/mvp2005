// renderclientpool.h: the client that draws what is flat on the screen, the pictures and the text of the
// menus and of what is shown over the play. They wait in lists until the frame is drawn. Names are ours
// (evidence.tsv).
#ifndef RENDERCLIENTPOOL_H
#define RENDERCLIENTPOOL_H

#include "common/animation/animactor.h"
#include "common/render/renderquad.h"
#include "eagl/singledraw.h"
#include "eagl/state.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "rendermethods/Texture.h"

namespace EAGL {
class TAR;
}

// A line of text that waits to be drawn.
struct cRenderText {
    const unsigned short* mText; // 0x00
    float mX;                    // 0x04 as parts of the screen
    float mY;                    // 0x08
    int mFont;                   // 0x0C
    unsigned int mColour;        // 0x10
    float mShift;                // 0x14 how far SetWideScreenShift had moved things when it was added
    int mLayer;                  // 0x18 the lowest is drawn first
    int mOrder;                  // 0x1C when it was added, among those of one layer
    int mGroup;                  // 0x20 what is removed together
};

class cRenderClientPool : public cAnimClient {
public:
    enum {
        MENU_GROUP = 0,
        RUNNER_INSET_GROUP = 1,
        FIELDER_MARKER_GROUP = 4,
        FILM_GRAIN_GROUP = 5, // is drawn also while the debug menu leaves flat pictures out
        GROUPS = 6
    };

    cRenderClientPool(int maxPrimary, int maxAlternate, int textLength, int maxTexts);
    virtual ~cRenderClientPool();
    virtual void ClientSlot5() {}
    // Draws everything that waits, in the order of the layers.
    virtual void Update();

    void SetKeepPrimary(int keep);
    void ResetQueues();
    void ClearQueues();
    void ClearPrimaryQueues();
    void ClearAlternateQueue();
    // Queues a rectangle with a part of a texture. area is the corner to start at, then the width and
    // height. angle turns it round its middle. With a scene that scene is drawn instead of the picture.
    void AddTexture(EAGL::TAR* texture, const COORD4* area, float x, float y, float width, float height,
                    unsigned char layer, const cFloatColor& colour, int alternate, float angle,
                    cTPScene* scene, bool absolute, bool keepX, int scaleFirst);
    void AddTexture(EAGL::TAR* texture, const COORD4* area, float x, float y, float width, float height,
                    unsigned char layer, unsigned int colour, int alternate, float angle,
                    cTPScene* scene, bool absolute, bool keepX, int scaleFirst);
    // Queues a texture, by its corners on the screen and in the texture.
    void AddTexture(EAGL::TAR* texture, const COORD2* corners, const COORD2* textureCorners,
                    unsigned char layer, cFloatColor colour, bool absolute, bool keepX);
    // Queues a line of text and keeps a copy of it.
    void AddText(const unsigned short* text, int font, unsigned int colour, float x, float y,
                 unsigned char layer);
    // Forgets everything of a group.
    void RemoveGroup(int group);

private:
    enum {
        VERTICES = 6 // two triangles
    };

    // Tells the draw array where the vertices are.
    void SetUp();
    void RotatePoint(const COORD2& middle, COORD4& point, float angle);
    void RotateQuad(cRenderQuad* quad, float angle);
    // Adds a quad's two triangles to the vertices.
    void AddToBatch(const cRenderQuad* quad);
    void DrawBatch(EAGL::TAR* texture);

    int mKeepPrimary; // 0x24 a reset preserves the primary queues while this is set
    int mBatchCount;  // 0x28 how many quads the vertices hold

public:
    int mGroup; // 0x2C the group that new pictures and text belong to

private:
    float (*mCoordinates)[3];            // 0x30
    float (*mTextureCoordinates)[2];     // 0x34
    unsigned int* mColours;              // 0x38
    GeoPrim_Texture mGeoPrim;            // 0x3C
    EAGL::GeoPrimState mState;           // 0x7C
    EAGL::DrawArray mDrawArray;          // 0xB8
    int mMaxPrimary;                     // 0xF4
    int mMaxAlternate;                   // 0xF8
    int mMaxTexts;                       // 0xFC
    int mMaxTextLengths[GROUPS];         // 0x100 in letters
    int mPrimaryCount;                   // 0x118
    int mAlternateCount;                 // 0x11C
    int mTextCount;                      // 0x120
    int mTextLengths[GROUPS];            // 0x124
    cRenderQuad* mPrimaryQuads;          // 0x13C
    cRenderQuad* mAlternateQuads;        // 0x140
    cRenderText* mTexts;                 // 0x144
    unsigned short* mTextBuffers[GROUPS]; // 0x148
    float mColumn;                       // 0x160 the size of a pixel of a screen of 640 by 480
    float mRow;                          // 0x164

    // A matrix that turns x round. The constructor fills it and nothing reads it.
    static MATRIX4 smFlip;
};

extern cRenderClientPool* gRenderClientPool;

extern "C" void EnsureRenderClientPool(int alternate);
extern "C" void ReleaseRenderClientPool();

#endif

// renderclientpool.cpp: cRenderClientPool, the pictures and the text of the menus. See renderclientpool.h.
// Built inside render_all.cpp; the file name is ours.
#include "common/render/renderclientpool.h"

#include "common/animation/animclientregistry.h"
#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/deleteandclear.h"
#include "common/render/native_render_api.h"
#include "common/render/widescreen.h"
#include "eagl/viewport.h"
#include "realcore/realstd/ustr.h"
#include "realgraph/realfont/font.h"

#include <math.h>
#include <stdlib.h>

// Whether the debug menu leaves flat pictures out.
extern bool gHideFlatPictures;

cRenderClientPool* gRenderClientPool = 0;

// While something is drawn that belongs to one side of the screen, how far it moves to stay there, as a
// part of the screen's width.
bool gIsWideScreenShiftOn = false;
float gWideScreenShift = 0.0f;

// How many pictures and lines of text were added to this frame.
int gSubmissionOrder = 0;
// The render method's first input. It is not used.
int gPoolParameters[4] = {0, 0, 0, 0};

// Later than every layer.
#define NO_LAYER 9999999

// The column that the menus' 640 columns are measured from.
#define MENU_CENTRE 320

// The shape of a picture that is not wide.
inline float GetNormalAspect()
{
    return 4.0f / 3.0f;
}

// Orders the waiting pictures by their layer, and those of one layer by when they were added.
int CompareQuads(const void* a, const void* b)
{
    const cRenderQuad* first = (const cRenderQuad*)a;
    const cRenderQuad* second = (const cRenderQuad*)b;
    if (first->mLayer < second->mLayer)
        return -1;
    if (first->mLayer > second->mLayer)
        return 1;
    if (first->mOrder < second->mOrder)
        return -1;
    return 1;
}

// The same for the lines of text.
int CompareTexts(const void* a, const void* b)
{
    const cRenderText* first = (const cRenderText*)a;
    const cRenderText* second = (const cRenderText*)b;
    if (first->mLayer < second->mLayer)
        return -1;
    if (first->mLayer > second->mLayer)
        return 1;
    if (first->mOrder < second->mOrder)
        return -1;
    return 1;
}

void SetWideScreenShift(bool on, int x)
{
    gIsWideScreenShiftOn = on;
    if (on && gRenderManager->GetWideAspectMode()) {
        static float width = gRenderManager->GetTargetWidth();
        int column = x - MENU_CENTRE;
        int wideX = column;
        int wideY = 0;
        StretchToWideScreen(&wideX, &wideY, 1);
        gWideScreenShift = (wideX - column) / width;
    } else {
        gWideScreenShift = 0.0f;
    }
}

void FitToWideScreenX(float* x, float* y, int absolute, int keepX)
{
    if (gRenderManager->GetWideAspectMode()) {
        static float aspect = GetNormalAspect();
        static float width = gRenderManager->GetTargetWidth();
        static float height = gRenderManager->GetTargetHeight();
        static float fitted = MIN(height * aspect, width);
        static float scale = fitted / width;
        static float margin = (width - fitted) * 0.5f / width;
        if (!keepX && !absolute) {
            *x *= scale;
            *x += margin;
        }
        *x += gWideScreenShift;
    }
}

void FitToWideScreenWidth(float* width, float* height, int absolute, int keepX)
{
    if (gRenderManager->GetWideAspectMode()) {
        static float aspect = GetNormalAspect();
        static float targetWidth = gRenderManager->GetTargetWidth();
        static float targetHeight = gRenderManager->GetTargetHeight();
        static float fitted = MIN(targetHeight * aspect, targetWidth);
        static float scale = fitted / targetWidth;
        if (!absolute)
            *width *= scale;
    }
}

void StretchToWideScreen(int* x, int* y, int stretch)
{
    if (gRenderManager->GetWideAspectMode() && stretch) {
        static float aspect = GetNormalAspect();
        static float width = gRenderManager->GetTargetWidth();
        static float height = gRenderManager->GetTargetHeight();
        static float fitted = MIN(height * aspect, width);
        static float scale = width / fitted;
        *x = (int)(*x * scale);
    }
}

// What lies between two points, and the move of one by that much.
inline COORD2 operator-(const COORD2& a, const COORD2& b)
{
    COORD2 c;
    c.x = a.x - b.x;
    c.y = a.y - b.y;
    return c;
}

inline COORD2& operator+=(COORD2& a, const COORD2& b)
{
    a.x += b.x;
    a.y += b.y;
    return a;
}

// Makes room for this many pictures in each of the two lists, for this many lines of text and for this many
// letters in each group.
cRenderClientPool::cRenderClientPool(int maxPrimary, int maxAlternate, int textLength, int maxTexts)
    : cAnimClient(10, 0), mKeepPrimary(0)
{
    gRenderClientPool = this;
    mGroup = 0;
    mMaxPrimary = maxPrimary;
    mMaxAlternate = maxAlternate;
    mMaxTexts = maxTexts;
    mPrimaryQuads = new ((cMemHeap*)0x100) cRenderQuad[maxPrimary];
    mAlternateQuads = new ((cMemHeap*)0x100) cRenderQuad[maxAlternate];
    mTexts = new ((cMemHeap*)0x100) cRenderText[maxTexts];
    mPrimaryCount = 0;
    mAlternateCount = 0;
    mTextCount = 0;
    for (int i = 0; i < GROUPS; ++i) {
        mMaxTextLengths[i] = textLength;
        mTextBuffers[i] = new ((cMemHeap*)0x100) unsigned short[textLength];
        mTextLengths[i] = 0;
    }
    MATRIX4 flip = {{-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                     0.0f,  0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}};
    smFlip = flip;
    mBatchCount = 0;
    int vertices = MAX(mMaxAlternate, mMaxPrimary) * VERTICES;
    mCoordinates = new ((cMemHeap*)0x100) float[vertices][3];
    mTextureCoordinates = new ((cMemHeap*)0x100) float[vertices][2];
    mColours = new ((cMemHeap*)0x100) unsigned int[vertices];
    mColumn = 1.0f / 640.0f;
    mRow = 1.0f / 480.0f;
    ResetQueues();
    SetUp();
}

// Frees the lists and the vertices.
cRenderClientPool::~cRenderClientPool()
{
    DELETE_ARRAY_AND_CLEAR(mPrimaryQuads);
    DELETE_ARRAY_AND_CLEAR(mAlternateQuads);
    DELETE_ARRAY_AND_CLEAR(mTexts);
    for (int i = 0; i < GROUPS; ++i) {
        DELETE_ARRAY_AND_CLEAR(mTextBuffers[i]);
    }
    delete[] mCoordinates;
    delete[] mTextureCoordinates;
    delete[] mColours;
    gRenderClientPool = 0;
}

// The draw array keeps where each input is. Only the texture changes from one batch to the next. It is
// told that there are 1200 vertices; the game's lists have 270 and 130 pictures, so 1620 and 780.
void cRenderClientPool::SetUp()
{
    EAGL::GeoPrimState state;
    mDrawArray.SetGeoPrim(&mGeoPrim);
    mDrawArray.Lock();
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Parameters", gPoolParameters, sizeof(int), 1);
    mDrawArray.SetVar("Coordinates", mCoordinates, sizeof(COORD3), 1200);
    mDrawArray.SetVar("UV", mTextureCoordinates, sizeof(COORD2), 1200);
    mDrawArray.SetVar("Colours", mColours, sizeof(EAGL::Colour), 1200);
    mState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mState.SetShading(EAGL::S_GOURAUD);
    mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    mState.SetCullEnable(false);
    mState.SetTextureEnable(true);
    mState.SetTransparencyMethod(EAGL::TM_ALPHA);
    mState.SetAlphaTestEnable(false);
    mDrawArray.SetVar("State", &mState, sizeof(EAGL::GeoPrimState), 1);
    mDrawArray.SetVar("MVMatrix", (void*)EAGL::ViewPort::gpModelViewMatrix, sizeof(MATRIX4), 1);
    mDrawArray.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    mDrawArray.Unlock();
    for (int i = 0; i < mMaxPrimary; ++i) {
        for (int j = 0; j < cRenderQuad::CORNERS; ++j) {
            mPrimaryQuads[i].mPoints[j].z = 0.0f;
            mPrimaryQuads[i].mPoints[j].w = 1.0f;
            mPrimaryQuads[i].mTexturePoints[j].z = 1.0f;
            mPrimaryQuads[i].mTexturePoints[j].w = 1.0f;
        }
    }
    for (int i = 0; i < mMaxAlternate; ++i) {
        for (int j = 0; j < cRenderQuad::CORNERS; ++j) {
            mAlternateQuads[i].mPoints[j].z = 0.0f;
            mAlternateQuads[i].mPoints[j].w = 1.0f;
            mAlternateQuads[i].mTexturePoints[j].z = 1.0f;
            mAlternateQuads[i].mTexturePoints[j].w = 1.0f;
        }
    }
    ResetQueues();
}

// Turns a point round the middle. An angle below zero counts as zero and one above a whole turn as a whole
// turn.
void cRenderClientPool::RotatePoint(const COORD2& middle, COORD4& point, float angle)
{
    COORD2 corner = {0.0f, 0.0f};
    corner.x = point.x;
    corner.y = point.y;
    COORD2 offset = corner - middle;
    if (angle < 0.0f)
        angle = 0.0f;
    if (angle > (float)M_PI * 2.0f)
        angle = (float)M_PI * 2.0f;
    if (angle > (float)M_PI)
        angle -= (float)M_PI * 2.0f;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    COORD2 turned;
    turned.x = offset.x * cosine - offset.y * sine;
    turned.y = offset.x * sine + offset.y * cosine;
    turned += middle;
    point.x = turned.x;
    point.y = turned.y;
}

// Turns a picture round its middle.
void cRenderClientPool::RotateQuad(cRenderQuad* quad, float angle)
{
    COORD2 middle;
    middle.x = (quad->mPoints[0].x + quad->mPoints[1].x) * 0.5f;
    middle.y = (quad->mPoints[0].y + quad->mPoints[3].y) * 0.5f;
    RotatePoint(middle, quad->mPoints[0], angle);
    RotatePoint(middle, quad->mPoints[1], angle);
    RotatePoint(middle, quad->mPoints[2], angle);
    RotatePoint(middle, quad->mPoints[3], angle);
}

void cRenderClientPool::AddTexture(EAGL::TAR* texture, const COORD4* area, float x, float y,
                                   float width, float height, float angle, unsigned char layer,
                                   const cFloatColor& colour, int alternate, cTPScene* scene,
                                   bool absolute, bool keepX, int scaleFirst)
{
    AddTexture(texture, area, x, y, width, height, angle, layer, colour.PackRgba(), alternate, scene,
               absolute, keepX, scaleFirst);
}

// A picture that is turned is given in pixels of a screen of 640 by 480, so that it keeps its shape, and is
// not fitted to a wide screen. One that is not turned is given in parts of the screen.
void cRenderClientPool::AddTexture(EAGL::TAR* texture, const COORD4* area, float x, float y,
                                   float width, float height, const float angle, unsigned char layer,
                                   unsigned int colour, int alternate, cTPScene* scene, bool absolute,
                                   bool keepX, int scaleFirst)
{
    COORD4 textureArea = *area;
    textureArea.z += textureArea.x;
    textureArea.w += textureArea.y;
    int targetWidth = gRenderManager->GetTargetWidth();
    int targetHeight = gRenderManager->GetTargetHeight();
    cRenderQuad* quad;
    if (!alternate) {
        if (mPrimaryCount >= mMaxPrimary)
            return;
        quad = &mPrimaryQuads[mPrimaryCount];
        quad->mGroup = mGroup;
        ++mPrimaryCount;
    } else {
        if (mAlternateCount >= mMaxAlternate)
            return;
        quad = &mAlternateQuads[mAlternateCount];
        quad->mGroup = mGroup;
        ++mAlternateCount;
    }
    COORD4* point = quad->mPoints;
    COORD4* texturePoint = quad->mTexturePoints;
    quad->mScene = scene;
    quad->mColour.c = colour;
    quad->mTexture = texture;
    quad->mLayer = layer;
    quad->mOrder = gSubmissionOrder++;
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    if (gRenderManager->GetWideAspectMode()) {
        if (angle == 0.0f) {
            FitToWideScreenX(&x, &y, absolute, keepX);
            FitToWideScreenWidth(&width, &height, absolute, keepX);
        }
    } else {
        FitToWideScreenX(&x, &y, absolute, keepX);
        FitToWideScreenWidth(&width, &height, absolute, keepX);
    }
    left = x;
    top = y;
    right = x + width;
    bottom = y + height;
    if (angle == 0.0f || scaleFirst) {
        left *= targetWidth;
        top *= targetHeight;
        right *= targetWidth;
        bottom *= targetHeight;
    }
    point->x = left;
    point->y = top;
    texturePoint->x = textureArea.x;
    texturePoint->y = textureArea.y;
    ++point;
    ++texturePoint;
    point->x = right;
    point->y = top;
    texturePoint->x = textureArea.z;
    texturePoint->y = textureArea.y;
    ++point;
    ++texturePoint;
    point->x = left;
    point->y = bottom;
    texturePoint->x = textureArea.x;
    texturePoint->y = textureArea.w;
    ++point;
    ++texturePoint;
    point->x = right;
    point->y = bottom;
    texturePoint->x = textureArea.z;
    texturePoint->y = textureArea.w;
    if (angle != 0.0f) {
        RotateQuad(quad, angle);
        for (int i = 0; i < cRenderQuad::CORNERS; ++i) {
            quad->mPoints[i].x *= targetWidth * mColumn;
            quad->mPoints[i].y *= targetHeight * mRow;
        }
    }
}

void cRenderClientPool::AddTexture(EAGL::TAR* texture, const COORD2* corners,
                                   const COORD2* textureCorners, unsigned char layer, cFloatColor colour,
                                   bool absolute, bool keepX)
{
    if (mPrimaryCount < mMaxPrimary) {
        cRenderQuad* quad = &mPrimaryQuads[mPrimaryCount];
        quad->mGroup = mGroup;
        ++mPrimaryCount;
        int targetWidth = gRenderManager->GetTargetWidth();
        int targetHeight = gRenderManager->GetTargetHeight();
        COORD4* texturePoint = quad->mTexturePoints;
        COORD4* point = quad->mPoints;
        quad->mScene = 0;
        quad->mColour.c = colour.PackRgba();
        quad->mTexture = texture;
        quad->mLayer = layer;
        quad->mOrder = gSubmissionOrder++;
        for (int i = 0; i < cRenderQuad::CORNERS; ++i) {
            float x = corners[i].x;
            float y = corners[i].y;
            FitToWideScreenX(&x, &y, absolute, keepX);
            point->x = x * targetWidth;
            point->y = y * targetHeight;
            ++point;
            texturePoint->x = textureCorners[i].x;
            texturePoint->y = textureCorners[i].y;
            ++texturePoint;
        }
    }
}

// When the letters no longer fit in the group's buffer the line is still counted, so what its place in the
// list held before is drawn again.
void cRenderClientPool::AddText(const unsigned short* text, int font, unsigned int colour, float x, float y,
                                unsigned char layer)
{
    if (mTextCount < mMaxTexts) {
        cRenderText* record = &mTexts[mTextCount];
        record->mGroup = mGroup;
        ++mTextCount;
        int length = USTR_strlen(text) + 1;
        if (length + mTextLengths[mGroup] < mMaxTextLengths[mGroup]) {
            unsigned short* copy = mTextBuffers[mGroup] + mTextLengths[mGroup];
            mTextLengths[mGroup] += length;
            USTR_strcpy(copy, text);
            record->mText = copy;
            record->mX = x;
            record->mY = y;
            record->mFont = font;
            record->mColour = colour;
            record->mShift = gWideScreenShift;
            record->mLayer = layer;
            record->mOrder = gSubmissionOrder++;
        }
    }
}

// The last one takes the place of each one that is removed. The numbering starts over and the primary
// queues are no longer kept, whatever the other groups have waiting.
void cRenderClientPool::RemoveGroup(int group)
{
    int i;
    cRenderQuad* quad;
    cRenderText* text;
    i = 0;
    while (i < mPrimaryCount) {
        quad = &mPrimaryQuads[i];
        if (quad->mGroup == group)
            *quad = mPrimaryQuads[--mPrimaryCount];
        else
            ++i;
    }
    i = 0;
    while (i < mAlternateCount) {
        quad = &mAlternateQuads[i];
        if (quad->mGroup == group)
            *quad = mAlternateQuads[--mAlternateCount];
        else
            ++i;
    }
    i = 0;
    while (i < mTextCount) {
        text = &mTexts[i];
        if (text->mGroup == group)
            *text = mTexts[--mTextCount];
        else
            ++i;
    }
    mTextLengths[group] = 0;
    gSubmissionOrder = 0;
    mKeepPrimary = 0;
}

// Pictures that follow each other in the list with the same texture are drawn together. In one layer the
// pictures come before the text.
void cRenderClientPool::Update()
{
    cRenderManager* renderManager = gRenderManager;
    int targetWidth = renderManager->GetTargetWidth();
    int targetHeight = gRenderManager->GetTargetHeight();
    int texts = 0;
    renderManager->DisableDepthWrites();
    cRenderText* text = 0;
    int quads;
    cRenderQuad* quad;
    if (!mKeepPrimary) {
        quads = mPrimaryCount;
        quad = mPrimaryQuads;
        texts = mTextCount;
        text = mTexts;
    } else {
        quads = mAlternateCount;
        quad = mAlternateQuads;
    }
    if (quads && quad)
        qsort(quad, quads, sizeof(cRenderQuad), CompareQuads);
    if (texts && text)
        qsort(text, texts, sizeof(cRenderText), CompareTexts);
    mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    cRenderQuad* nextQuad = quad;
    cRenderText* nextText = text;
    EAGL::TAR* texture = nextQuad->mTexture;
    int quadLayer = NO_LAYER;
    if (quads)
        quadLayer = nextQuad->mLayer;
    int textLayer = NO_LAYER;
    if (texts)
        textLayer = nextText->mLayer;
    while (quads > 0 || texts > 0) {
        if (quads > 0) {
            while (quads > 0 && nextQuad->mLayer <= textLayer) {
                while (quads > 0 && nextQuad->mLayer <= textLayer && texture == nextQuad->mTexture) {
                    cTPScene* scene = nextQuad->mScene;
                    if (scene) {
                        renderManager->EnableDepthWrites();
                        DrawAnimOwner(scene);
                        renderManager->DisableDepthWrites();
                    } else if (gHideFlatPictures) {
                        if (nextQuad->mGroup == FILM_GRAIN_GROUP) {
                            AddToBatch(nextQuad);
                            ++mBatchCount;
                        }
                    } else {
                        AddToBatch(nextQuad);
                        ++mBatchCount;
                    }
                    ++nextQuad;
                    --quads;
                }
                if (mBatchCount) {
                    DrawBatch(texture);
                    mBatchCount = 0;
                }
                if (quads > 0)
                    texture = nextQuad->mTexture;
            }
            quadLayer = NO_LAYER;
            if (quads)
                quadLayer = nextQuad->mLayer;
        }
        if (texts > 0) {
            while (texts > 0 && nextText->mLayer < quadLayer) {
                float x = nextText->mX;
                float y = nextText->mY;
                float columnScale = 1.0f;
                float rowScale = 1.0f;
                FitToWideScreenX(&x, &y, 0, 0);
                x += nextText->mShift;
                x *= targetWidth;
                y *= targetHeight;
                FONT* font = lbl_8061E978->GetFont(nextText->mFont);
                font->states[0] = nextText->mColour;
                if (targetWidth != gRenderManager->GetRenderWidth() &&
                    targetHeight != gRenderManager->GetRenderHeight()) {
                    columnScale = FONT_getscalex(font);
                    rowScale = FONT_getscaley(font);
                    FONT_setscalex(font, (float)targetWidth / gRenderManager->GetRenderWidth());
                    FONT_setscaley(font, (float)targetHeight / gRenderManager->GetRenderHeight());
                }
                if (!gHideFlatPictures)
                    FONT_drawtext16(font, x, y, nextText->mText);
                if (targetWidth != gRenderManager->GetRenderWidth() &&
                    targetHeight != gRenderManager->GetRenderHeight()) {
                    FONT_setscalex(font, columnScale);
                    FONT_setscaley(font, rowScale);
                }
                ++nextText;
                --texts;
            }
            textLayer = NO_LAYER;
            if (texts)
                textLayer = nextText->mLayer;
        }
    }
    renderManager->EnableDepthWrites();
}

// The triangles are a, b, d and a, d, c.
void cRenderClientPool::AddToBatch(const cRenderQuad* quad)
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

// Draws the pictures that the vertices hold, with one texture.
void cRenderClientPool::DrawBatch(EAGL::TAR* texture)
{
    mDrawArray.Lock();
    mDrawArray.SetVar("Texture", texture, sizeof(EAGL::TAR), -1);
    mDrawArray.Unlock();
    mDrawArray.Draw(mBatchCount * VERTICES);
}

// Creates the shared pool with the capacities requested by the startup mode.
extern "C" void EnsureRenderClientPool(int alternate)
{
    if (!gRenderClientPool) {
        if (alternate) {
            gRenderClientPool = new ((cMemHeap*)0x100) cRenderClientPool(270, 0, 4096, 300);
        } else {
            gRenderClientPool = new ((cMemHeap*)0x100) cRenderClientPool(130, 30, 2048, 165);
        }
    }
}

// Runs the concrete pool destructor and drops the shared reference.
extern "C" void ReleaseRenderClientPool()
{
    if (gRenderClientPool) {
        delete gRenderClientPool;
        gRenderClientPool = 0;
    }
}

// A subsequent reset preserves the primary queues while this flag is set.
void cRenderClientPool::SetKeepPrimary(int keep)
{
    mKeepPrimary = keep;
}

// Restarts the submission sequence and clears the appropriate queues for this reset.
void cRenderClientPool::ResetQueues()
{
    if (mKeepPrimary)
        ClearAlternateQueue();
    else
        ClearPrimaryQueues();
    gSubmissionOrder = 0;
    mKeepPrimary = 0;
}

// Discards all pending render submissions.
void cRenderClientPool::ClearQueues()
{
    ClearPrimaryQueues();
    ClearAlternateQueue();
}

// Clears the primary draw and text queues and rewinds each text buffer.
void cRenderClientPool::ClearPrimaryQueues()
{
    for (int i = 0; i < 6; ++i)
        mTextLengths[i] = 0;
    mPrimaryCount = 0;
    mTextCount = 0;
}

// Discards submissions from the alternate draw queue.
void cRenderClientPool::ClearAlternateQueue()
{
    mAlternateCount = 0;
}

// rendermanager.cpp: starting and ending a picture, what is drawn over it, and the loading screens.
// Built inside render_all.cpp; the file name is ours.
#include "common/ai/scenes/presentationview.h"
#include "common/camera/cameraview.h"
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/irradiance.h"
#include "eagl/printmessage.h"
#include "eagl/skeleton.h"
#include "eagl/rendercontext.h"
#include "eagl/singledraw.h"
#include "eagl/tar.h"
#include "eagl/tevstage.h"
#include "eagl/viewport.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realsystem/inittmr.h"
#include "realgraph/realshape/shape.h"
#include "common/render/debugtext.h"
#include "unk/platformruntime.h"
#include <stdio.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern "C" {
void FONT_drawtext16(FONT* font, float x, float y, const unsigned short* text);
void FONT_drawtextfa(FONT* font, float x, float y, const char* format, ...);
int SYNCTASK_add(int (*task)(int, int), int interval, int initialDelay);
void DCStoreRange(void* address, unsigned long size);
void ReleaseResourceArchiveBuffer(void* buffer, int archive);
const void* BIG_entrydata(const void* header, const char* filename);
int SHAPE_createsize(int width, int height, int bpp, int mipmaps, int clutbpp, int commentSize, int metalSize);
int PollPlatformResetAndDrive(int, int);
void VISetBlack(int black);
void VIFlush();
void VIWaitForRetrace();
unsigned long VIGetDTVStatus();
unsigned long OSGetProgressiveMode();
void OSSetProgressiveMode(unsigned long on);
unsigned long OSGetResetCode();
void* AllocateRenderMemory(unsigned int size, const char* name);
void FreeRenderMemory(void* memory, unsigned int size);
void EnsureRenderClientPool(int alternate);
void ReleaseRenderClientPool();
EAGL::TAR* PrepareBackBufferCopy(int width, int height, int depth);
void FONT_init();
void FONT_restore();
void FONT_installdriver(FONTDRIVER* driver);
void FONT_installdriverextensions(const FONTDRIVEREXT* extensions);
}

extern GXRenderModeObj GXNtsc480Prog;
extern GXRenderModeObj GXNtsc480IntDf;

// Whether the players' states are written on the screen, and how far down the next line goes.
extern bool gDisplayLodStats;
extern float gLodStatsY;
// The picture's number since the game started.
extern int lbl_8061E9F4;
// Set in the debug menu to stop waiting for the television's refresh, and what was last applied.
extern bool gForceVSyncOff;
extern bool lbl_8061FF10;
// When the loading screen of a game and the start-up picture went up, in timer ticks.
extern int lbl_8061FF38;
extern int lbl_8061FF3C;

// What a texture is drawn over the screen with, and the view it is drawn through.
extern EAGL::DrawTextured* lbl_8061FED4;
extern EAGL::ViewPort* lbl_8061FED8;

// Draws a texture over the screen, at once, with its position and size in pixels.
void DrawTextureAtPixel(EAGL::TAR* texture, int x, int y, int width, int height, unsigned int colour)
{
    float screenWidth;
    float screenHeight;
    lbl_8061FEDC->GetRenderContext()->GetSize(screenWidth, screenHeight);
    float left, top, viewWidth, viewHeight, nearDepth, farDepth;
    lbl_8061FEDC->GetDefaultView()->mViewPort->GetShape(left, top, viewWidth, viewHeight, nearDepth, farDepth);
    lbl_8061FED8->SetShape(left, top, viewWidth, viewHeight, nearDepth, farDepth);
    lbl_8061FED8->SetOrthographicScreenSpace(0.5f, 50.0f);
    EAGL::GeoPrimState* state = lbl_8061FED4->GetState();
    state->SetAlphaTestEnable(false);
    state->SetPrimitiveType(EAGL::PT_QUADLIST);
    state->EXTENSION_OBJ.SetZWritesEnable(false);
    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
    state->SetAlphaBlendMode(EAGL::ABM_OFF);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
    lbl_8061FED8->BeginView();
    lbl_8061FED4->SetTexture(texture);
    lbl_8061FED4->Begin(EAGL::PT_QUADLIST);
    COORD3 corner;
    COORD2 textureCorner;
    corner.x = x;
    corner.y = y;
    corner.z = -10.0f;
    textureCorner.x = 0.0f;
    textureCorner.y = 0.0f;
    lbl_8061FED4->AddVertex(corner, colour, textureCorner);
    corner.x = x + width;
    textureCorner.x = 1.0f;
    lbl_8061FED4->AddVertex(corner, colour, textureCorner);
    corner.y = y + height;
    textureCorner.y = 1.0f;
    lbl_8061FED4->AddVertex(corner, colour, textureCorner);
    corner.x = x;
    textureCorner.x = 0.0f;
    lbl_8061FED4->AddVertex(corner, colour, textureCorner);
    lbl_8061FED4->End();
    lbl_8061FED4->InternalFlush();
    lbl_8061FED8->EndView();
    EAGL::TevStage::SetPS2StyleOverBright(true, false);
}

// Starts with nothing to draw into.
RenderTargetBuffers::RenderTargetBuffers()
{
    mTextureShape = 0;
    mCaptureShape = 0;
    mpCaptureTexture = 0;
    mTexture = 0;
    mUnk18 = 0;
    mViewPort = 0;
    mContext = 0;
}

// Makes both textures at this size, and a view that covers the whole of them.
int RenderTargetBuffers::Create(unsigned int width, unsigned int height, int depth, int, int)
{
    Release();
    mWidth = width;
    mHeight = height;
    mDepth = depth;
    mTextureShape = SHAPE_create(width, height, depth, 0, 0, 0, 0, 0);
    mTextureShape->swizzled = 1;
    mTextureShape->type = GSH_ARGB_8888;
    mTexture = new EAGL::TAR(mTextureShape);
    mTexture->SetClampMode(EAGL::CM_CLAMP);
    mCaptureShape = SHAPE_create(width, height, depth, 0, 0, 0, 0, 0);
    mCaptureShape->type = GSH_ARGB_8888;
    mCaptureShape->swizzled = 1;
    mpCaptureTexture = new EAGL::TAR(mCaptureShape);
    mpCaptureTexture->SetClampMode(EAGL::CM_CLAMP);
    mUnk18 = 0;
    mContext = EAGL::Device::Get()->NewTextureRenderContext();
    mContext->SetupFrameBuffers(mTexture, mUnk18);
    mViewPort = mContext->NewViewPort();
    mViewPort->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
    mViewPort->SetBackgroundColour(0);
    return 1;
}

// Frees the view and both textures.
int RenderTargetBuffers::Release()
{
    if (mContext && mViewPort) {
        mContext->DeleteViewPort(mViewPort);
        EAGL::Device::Get()->DeleteTextureRenderContext(mContext);
        mContext = 0;
        mViewPort = 0;
    }
    if (mTexture) {
        delete mTexture;
        mTexture = 0;
    }
    if (mUnk18) {
        delete mUnk18;
        mUnk18 = 0;
    }
    if (mpCaptureTexture) {
        delete mpCaptureTexture;
        mpCaptureTexture = 0;
    }
    if (mTextureShape) {
        delete mTextureShape;
        mTextureShape = 0;
    }
    if (mCaptureShape) {
        delete mCaptureShape;
        mCaptureShape = 0;
    }
    return 1;
}

// The texture is finished: takes it off the screen, then draws the saved corner back.
void RenderTargetBuffers::FinishFramebuffer()
{
    CopyFramebuffer(mTexture);
    DrawTextureAtPixel(mpCaptureTexture, 0, 0, mWidth, mHeight, 0xFFFFFFFF);
}

// Copies the corner of the screen that is the size of the texture.
void RenderTargetBuffers::CopyFramebuffer(EAGL::TAR* texture)
{
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetEFBCopy(0, 0, mWidth, mHeight, mWidth, mHeight,
                                                                 GX_TF_RGBA8, 0);
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.GetEFBAsTAR(texture, false, true, false);
}

// Sets up what nothing reads.
Unk80308C74::Unk80308C74()
{
    for (int i = 0; i < 6; ++i) {
        mEntries[i].mUnkC.x = 0.0f;
        COORD3& v = mEntries[i].mUnk0;
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
    mUnkB4 = 4;
    mUnkB8 = 2;
    mUnkBC = 3;
    mUnkC0 = 1;
    mUnkC4 = 0;
    mUnkC8 = 5;
    mUnkCC = 6;
}

// Holds nothing that needs freeing.
Unk80308C74::~Unk80308C74()
{
}

// The light that falls on the players from the stadium around them.
extern EAGL::Irradiance lbl_8068F0CC;

// The first one made becomes the manager.
cRenderManager::cRenderManager()
    : mSavedPictureShape(0), mSavedPicture(0), mClientPool(0), mDepthWrites(1), mUnk64(1), mUnk200(1)
{
    lbl_8068F0CC.Clear();
    mShapeDraw = 0;
    mUnk1F8 = 0;
    mUnk1FC = 0;
    if (!lbl_8061FEDC)
        lbl_8061FEDC = this;
    mPiPFrameDraw = 0;
    mBackBufferCopy = 0;
    mLoadingBar = 0;
    mLoadingBarTexture = 0;
    mLoadingBarShapes = 0;
    mShapeDrawReady = 0;
    mWideAspectMode = 0;
    mWideAspectOverride = 0;
    mUnk20 = 0;
    mUnk24 = 0;
    mTextureWidth = 256;
    mTargetIsTexture = 0;
    mTextureHeight = 256;
    mUnk34 = 0;
}

// Shuts the graphics down with the manager.
void cRenderManager::Destroy()
{
    if (lbl_8061FEDC) {
        delete lbl_8061FEDC;
        lbl_8061FEDC = 0;
    }
}

// Turns depth writes off for what is drawn next.
void cRenderManager::DisableDepthWrites()
{
    mDepthWrites = 0;
    mpTargets->mpContext->SetZWritesEnable(false);
}

// Turns depth writes back on.
void cRenderManager::EnableDepthWrites()
{
    mDepthWrites = 1;
    mpTargets->mpContext->SetZWritesEnable(true);
}

// After a reset, progressive scan is kept only if it was on and its cable is still there.
void cRenderManager::SetUpScreen(int width, int height, int colourDepth, int zDepth, bool waitForRefresh)
{
    mpTargets->mpContext->SetSize(width, height);
    mpTargets->mpContext->EXTENSION_OBJ.SetFifoSize(0x20000);
    EAGL::RenderContextExtension::SetDebugTokenEnable(false);
    if (gForceVSyncOff)
        mpTargets->mpContext->SetSyncToVBL(false);
    else
        mpTargets->mpContext->SetSyncToVBL(waitForRefresh);
    Unk80312DA8();
    if ((OSGetResetCode() & 0x80000000) && OSGetProgressiveMode() && VIGetDTVStatus() == 1)
        lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetRenderMode(GXNtsc480Prog, 16);
    mpTargets->mpContext->SetupFrameBuffers();
    float screenWidth;
    float screenHeight;
    mpTargets->mpContext->GetSize(screenWidth, screenHeight);
    mRenderWidth = (int)screenWidth;
    mRenderHeight = (int)screenHeight;
    mColourDepth = mpTargets->mpContext->GetColourDepth();
    Unk80312DAC(1);
}

// Changes to progressive scan behind a black screen.
void cRenderManager::SetProgressiveScan()
{
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    OSSetProgressiveMode(1);
    mpTargets->mpContext->EXTENSION_OBJ.SetRenderMode(GXNtsc480Prog, 16);
    mpTargets->mpContext->SetupFrameBuffers();
}

// Changes back to an interlaced picture behind a black screen.
void cRenderManager::SetInterlacedScan()
{
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    OSSetProgressiveMode(0);
    mpTargets->mpContext->EXTENSION_OBJ.SetRenderMode(GXNtsc480IntDf, 16);
    mpTargets->mpContext->SetupFrameBuffers();
}

// Ends the black screen of a change of scan.
void cRenderManager::ShowScreen()
{
    VISetBlack(0);
    VIFlush();
    VIWaitForRetrace();
}

// Makes the first texture the game can draw into, 128 pixels a side.
void cRenderManager::CreateTextureTarget()
{
    mpTargets->mTextureTargets[0].Create(128, 128, 32, 0, 0);
    if (mpTargets->mTextureTargets[0].GetTexture())
        mpTargets->mTextureTargets[0].GetTexture()->SetClampMode(EAGL::CM_CLAMP);
}

// Lets go of everything Init made, and of the loading bar.
cRenderManager::~cRenderManager()
{
    RestoreScreenClear();
    if (mPiPFrameDraw) {
        delete mPiPFrameDraw;
        mPiPFrameDraw = 0;
    }
    EAGLAnim::Initializer::CleanupInternal();
    FONT_restore();
    if (mLoadingBarTexture) {
        delete mLoadingBarTexture;
        mLoadingBarTexture = 0;
    }
    if (mLoadingBarShapes) {
        delete mLoadingBarShapes;
        mLoadingBarShapes = 0;
    }
    if (mpTargets->mpDefaultView) {
        delete mpTargets->mpDefaultView;
        mpTargets->mpDefaultView = 0;
    }
    ReleaseRenderClientPool();
    mClientPool = 0;
    EAGL::DynamicLoader::UnRegisterVar("&gFogParams");
    mpTargets->mpContext->DeleteViewPort(lbl_8061FED8);
    lbl_8061FED8 = 0;
    if (lbl_8061FED4) {
        delete lbl_8061FED4;
        lbl_8061FED4 = 0;
    }
    if (mShapeDraw) {
        delete mShapeDraw;
        mShapeDraw = 0;
    }
    mpTargets->mpDevice->DeleteRenderContext(mpTargets->mpContext);
    if (mpTargets->mpDevice) {
        delete mpTargets->mpDevice;
        mpTargets->mpDevice = 0;
    }
    if (mpTargets) {
        delete mpTargets;
        mpTargets = 0;
    }
}

// The pool of what is drawn in a picture, shared by the renderer's parts.
extern cRenderClientPool* lbl_8061FF44;
// The fonts' EAGL driver.
namespace EAGL {
extern FONTDRIVER EAGLdriver;
extern FONTDRIVEREXT EAGLdriverext;
}

void AllocateResourceTagStore();

// Starts EAGL, the screen, the animation library, the fonts, and what the game draws with.
void cRenderManager::Init()
{
    mpTargets = new ((cMemHeap*)0) RenderDeviceTargets;
    EAGL::Device::SetNewOverride(AllocateRenderMemory);
    EAGL::Device::SetDeleteOverride(FreeRenderMemory);
    EAGL::SetPrintMessageVerbosity(-1);
    mpTargets->mpDevice = new EAGL::Device;
    mpTargets->mpDevice->Init();
    mpTargets->mpContext = mpTargets->mpDevice->NewRenderContext();
    mWideAspectMode = 0;
    mWideAspectOverride = 0;
    SetUpScreen(640, 448, 24, 32, true);
    RegisterRenderStates();
    EAGLAnim::Initializer::InitInternal(ANIMATION_POOL_SIZE, false);
    mpTargets->mpDefaultView = new ((cMemHeap*)0) cPresentationView(0, 0, cPresentationView::kScreenView, 0);
    FONT_installdriver(&EAGL::EAGLdriver);
    FONT_installdriverextensions(&EAGL::EAGLdriverext);
    FONT_init();
    EnsureRenderClientPool(1);
    mClientPool = lbl_8061FF44;
    AllocateResourceTagStore();
    cCameraView* camera = new ((cMemHeap*)0) cCameraView(0);
    GetDefaultView()->mCameraView = camera;
    mPiPFrameDraw = new EAGL::DrawGouraud;
    mPiPFrameDraw->Init();
    EAGL::GeoPrimState* state = mPiPFrameDraw->GetState();
    state->SetAlphaTestEnable(true);
    state->SetAlphaTestMethod(EAGL::ATM_ALWAYS);
    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->EXTENSION_OBJ.SetZWritesEnable(true);
    mPiPFrameDraw->SetState(*state);
    lbl_8061FED4 = new EAGL::DrawTextured;
    lbl_8061FED4->Init();
    lbl_8061FED8 = mpTargets->mpContext->NewViewPort();
}

// Finds a loaded file's model, gives it its textures, and hands over the file's skeleton, if it has
// one.
EAGL::Model* FindModel(EAGL::DynamicLoader* loader, const char* shapes, EAGLAnim::Skeleton** skeleton)
{
    EAGL::Model* model = 0;
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    loader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    model = (EAGL::Model*)symbol.data;
    model->SetTextures(shapes);
    index = 0;
    void* address;
    if (loader->GetNextAddr(EAGL::DynamicLoader::SkeletonType, index, address))
        *skeleton = (EAGLAnim::Skeleton*)address;
    else
        *skeleton = 0;
    return model;
}

// Gives a model every texture of a file, matched by name. A texture with no long name, or one of
// more than four letters, goes by its four-letter name without the spaces after it.
void SetModelTextures(EAGL::Model* model, SHAPEFILE* shapes)
{
    int count = shapes->num;
    for (int i = 0; i < count; ++i) {
        SHAPE* shape = GetShape(shapes, i);
        char* name = SHAPE_longname(shape);
        if (!name || strlen(name) > 4) {
            char shortName[5];
            SHAPE_name(shapes, i, shortName);
            for (char* end = &shortName[3]; end >= shortName && *end == ' '; --end)
                *end = 0;
            name = shortName;
        }
        name[4] = 0;
        model->SetTexture(name, shape);
    }
}

// Asks the screen rather than the setting kept here.
int cRenderManager::GetDepthWrites()
{
    bool enable = false;
    mpTargets->mpContext->GetZWritesEnable(enable);
    return enable;
}

// Starts a picture. The players' debug lines start at the top of it again.
void cRenderManager::BeginPicture(int mode)
{
    if (mode == cPresentationView::kScreenView) {
        if (gDisplayLodStats)
            gLodStatsY = 0.1f;
        mpTargets->mpContext->BeginFrame();
    }
}

// Shows the finished picture. The debug menu's switch for the television's refresh works from the
// next one.
void cRenderManager::EndPicture(int mode)
{
    if (mode == cPresentationView::kScreenView) {
        mpTargets->mpContext->EndFrame();
        if (gForceVSyncOff != lbl_8061FF10) {
            lbl_8061FF10 = gForceVSyncOff;
            mpTargets->mpContext->SetSyncToVBL(!gForceVSyncOff);
            ReportDebugMessage("%d Switching it\n", lbl_8061E9F4);
        }
    }
}

// Makes what lines and triangles are drawn with, the first time one is drawn.
void cRenderManager::InitShapeDraw()
{
    mShapeDraw = new EAGL::DrawGouraud;
    mShapeDraw->Init();
    EAGL::GeoPrimState* state = mShapeDraw->GetState();
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    mShapeDrawReady = 1;
}

// Draws one line, at once.
void cRenderManager::DrawLine(COORD2 from, COORD2 to, cFloatColor color)
{
    if (!mShapeDrawReady)
        InitShapeDraw();
    const unsigned int width = lbl_8061FEDC->GetTargetWidth();
    const unsigned int height = lbl_8061FEDC->GetTargetHeight();
    COORD4 corners[4];
    corners[0].x = width * from.x;
    corners[0].y = height * from.y;
    corners[0].z = 0.0f;
    corners[0].w = 1.0f;
    corners[1].x = width * to.x;
    corners[1].y = height * to.y;
    corners[1].z = 0.0f;
    corners[1].w = 1.0f;
    unsigned int packed = color.PackRgba();
    mShapeDraw->Begin(EAGL::PT_LINELIST);
    mShapeDraw->AddVertex(corners[0], packed);
    mShapeDraw->AddVertex(corners[1], packed);
    mShapeDraw->End();
    mShapeDraw->Flush();
}

// Draws one filled triangle, at once.
void cRenderManager::DrawTriangle(COORD2 a, COORD2 b, COORD2 c, cFloatColor color)
{
    if (!mShapeDrawReady)
        InitShapeDraw();
    const unsigned int width = lbl_8061FEDC->GetTargetWidth();
    const unsigned int height = lbl_8061FEDC->GetTargetHeight();
    COORD4 corners[4];
    corners[0].x = width * a.x;
    corners[0].y = height * a.y;
    corners[0].z = 0.0f;
    corners[0].w = 1.0f;
    corners[1].x = width * b.x;
    corners[1].y = height * b.y;
    corners[1].z = 0.0f;
    corners[1].w = 1.0f;
    corners[2].x = width * c.x;
    corners[2].y = height * c.y;
    corners[2].z = 0.0f;
    corners[2].w = 1.0f;
    unsigned int packed = color.PackRgba();
    mShapeDraw->Begin(EAGL::PT_TRIANGLELIST);
    mShapeDraw->AddVertex(corners[0], packed);
    mShapeDraw->AddVertex(corners[1], packed);
    mShapeDraw->AddVertex(corners[2], packed);
    mShapeDraw->End();
    mShapeDraw->Flush();
}

// Draws translated text. The start-up screens draw before the fonts are loaded and use the one
// font that start-up has.
void cRenderManager::DrawText(float x, float y, const unsigned short* text, int white, int fontIndex)
{
    FONT* font = 0;
    if (lbl_8061E978)
        font = lbl_8061E978->GetFont(fontIndex);
    if (!font)
        font = GetDebugFont();
    if (!white)
        font->states[0] = cFloatColor(0.71f, 0.675f, 0.585f, 1.0f, 1.0f).PackRgba();
    else
        font->states[0] = cFloatColor(1.0f, 1.0f, 1.0f, 1.0f, 1.0f).PackRgba();
    FONT_drawtext16(font, x * mRenderWidth, y * mRenderHeight, text);
}

// Draws plain text, for the debug lines and the programmers' menus.
void cRenderManager::DrawText(float x, float y, const char* text, int white, int fontIndex)
{
    cAssetManager* assetManager = lbl_8061E978;
    if (!white)
        assetManager->GetFont(fontIndex)->states[0] = cFloatColor(0.71f, 0.675f, 0.585f, 1.0f, 1.0f).PackRgba();
    else
        assetManager->GetFont(fontIndex)->states[0] = cFloatColor(1.0f, 1.0f, 1.0f, 1.0f, 1.0f).PackRgba();
    FONT_drawtexta(assetManager->GetFont(fontIndex), x * mRenderWidth, y * mRenderHeight, text);
}

// For the screen, not for one of the textures.
inline void cRenderManager::BeginPicture()
{
    BeginPicture(cPresentationView::kScreenView);
}

inline void cRenderManager::EndPicture()
{
    EndPicture(cPresentationView::kScreenView);
}

// Draws it in the font that is always loaded.
inline void cRenderManager::DrawText(float x, float y, const char* text, unsigned int colour)
{
    DrawColouredText(x, y, text, colour, cAssetManager::kReservedFont);
}

// Draws plain text in any colour, or nothing while the font is not loaded.
void cRenderManager::DrawColouredText(float x, float y, const char* text, unsigned int colour,
                                      int fontIndex)
{
    if (lbl_8061E978 && lbl_8061E978->GetFont(fontIndex)) {
        lbl_8061E978->GetFont(fontIndex)->states[0] = colour;
        FONT_drawtexta(lbl_8061E978->GetFont(fontIndex), x * mRenderWidth, y * mRenderHeight, text);
    }
}

// Draws plain text at a place given in pixels, or nothing while the font is not loaded.
void cRenderManager::DrawTextAtPixel(int x, int y, const char* text, int white, int fontIndex)
{
    cAssetManager* assetManager = lbl_8061E978;
    if (assetManager && assetManager->GetFont(fontIndex)) {
        if (!white)
            assetManager->GetFont(fontIndex)->states[0] = 0x80B5AC95;
        else
            assetManager->GetFont(fontIndex)->states[0] = 0x80FFFFFF;
        FONT_drawtextfa(assetManager->GetFont(fontIndex), x, y, text);
    }
}

// Makes a viewport on the screen.
EAGL::ViewPort* cRenderManager::NewViewPort()
{
    return mpTargets->mpContext->NewViewPort();
}

// Frees a viewport from NewViewPort.
void cRenderManager::DeleteViewPort(EAGL::ViewPort* viewPort)
{
    mpTargets->mpContext->DeleteViewPort(viewPort);
}

// Puts a new picture on the ballpark's big screen: the game, or the ballpark's own picture while a home run
// is celebrated. The places in the texture are multiplied by 1279 and 447 for the game, and stay as they are
// for the ballpark's own. No known code reads mUnk200.
void cRenderManager::CaptureJumbotronPicture()
{
    mUnk200 = 1;
    EAGL::TAR* texture = lbl_8061E978->GetJumbotronTexture();
    if (!lbl_8061E978->IsJumbotronPictureShown()) {
        JumbotronTextureScaleFactors.x = 1279.0f;
        JumbotronTextureScaleFactors.y = 447.0f;
        JumbotronTextureScaleFactors.z = 1.0f;
        JumbotronTextureScaleFactors.w = 1.0f;
        lbl_8061E978->CaptureJumbotronPicture();
    } else {
        JumbotronTextureScaleFactors.x = 1.0f;
        JumbotronTextureScaleFactors.y = 1.0f;
        JumbotronTextureScaleFactors.z = 1.0f;
        JumbotronTextureScaleFactors.w = 1.0f;
        lbl_8061E978->CaptureJumbotronPicture();
    }
    texture->SetClampMode(EAGL::CM_CLAMP);
}

// Asks for a texture of 256 by 256 pixels, and gets none: PrepareBackBufferCopy always returns 0.
void cRenderManager::TakeBackBufferCopy()
{
    ReleaseBackBufferCopy();
    mBackBufferCopy = PrepareBackBufferCopy(256, 256, 16);
}

// Nothing happens when there is no copy.
void cRenderManager::ReleaseBackBufferCopy()
{
    if (mBackBufferCopy) {
        BackBufferCopy::Release();
        mBackBufferCopy = 0;
    }
}

// Draws the dark box that the numbers of a swing are written on.
void cRenderManager::DrawSwingNumbersBox()
{
    bool show = gFirstGameLoop->mScenes[0] && gDisplaySwingCalcs;
    if (show) {
        EAGL::DrawGouraud box;
        box.Init();
        EAGL::GeoPrimState* state = box.GetState();
        state->SetAlphaBlendMode(EAGL::ABM_BLEND);
        state->SetTransparencyMethod(EAGL::TM_ALPHA);
        const unsigned int width = lbl_8061FEDC->GetTargetWidth();
        const unsigned int height = lbl_8061FEDC->GetTargetHeight();
        float left = width * 0.08f;
        float right = width * 0.86f;
        float top = height * 0.22f;
        float bottom = height * 0.9f;
        COORD4 corners[4];
        corners[0].x = left;
        corners[0].y = top;
        corners[0].z = 0.0f;
        corners[0].w = 1.0f;
        corners[1].x = right;
        corners[1].y = top;
        corners[1].z = 0.0f;
        corners[1].w = 1.0f;
        corners[2].x = right;
        corners[2].y = bottom;
        corners[2].z = 0.0f;
        corners[2].w = 1.0f;
        corners[3].x = left;
        corners[3].y = bottom;
        corners[3].z = 0.0f;
        corners[3].w = 1.0f;
        EAGL::Colour colour = cFloatColor(64, 64, 128, 229).PackRgba();
        box.Begin(EAGL::PT_TRIANGLELIST);
        box.AddVertex(corners[0], colour);
        box.AddVertex(corners[1], colour);
        box.AddVertex(corners[2], colour);
        box.AddVertex(corners[0], colour);
        box.AddVertex(corners[2], colour);
        box.AddVertex(corners[3], colour);
        box.End();
        box.Flush();
    }
}

// Draws a texture on a picture of its own. The bar's texture leaves out its left and right tenths.
void cRenderManager::DrawTexture(EAGL::TAR* texture, float x, float y, float width, float height, int whole,
                                 int clear)
{
    COORD2 corners[4];
    corners[0].x = x;
    corners[0].y = y;
    corners[1].x = x + width;
    corners[1].y = y;
    corners[2].x = x;
    corners[2].y = y + height;
    corners[3].x = x + width;
    corners[3].y = y + height;
    COORD2 textureCorners[4];
    if (whole) {
        textureCorners[0].x = 0.0f;
        textureCorners[0].y = 0.0f;
        textureCorners[1].x = 1.0f;
        textureCorners[1].y = 0.0f;
        textureCorners[2].x = 0.0f;
        textureCorners[2].y = 1.0f;
        textureCorners[3].x = 1.0f;
        textureCorners[3].y = 1.0f;
    } else {
        textureCorners[0].x = 0.0f;
        textureCorners[0].y = 0.1f;
        textureCorners[1].x = 1.0f;
        textureCorners[1].y = 0.1f;
        textureCorners[2].x = 0.0f;
        textureCorners[2].y = 0.9f;
        textureCorners[3].x = 1.0f;
        textureCorners[3].y = 0.9f;
    }
    cFloatColor white(1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    BeginPicture(cPresentationView::kScreenView);
    cPresentationView* view = GetDefaultView();
    view->mViewPort->SetOrthographicScreenSpace(0.0f, 200.0f);
    view->mViewPort->BeginView();
    if (clear)
        view->Clear();
    mClientPool->ResetQueues();
    DrawStamp(texture, corners, textureCorners, 0, white);
    mClientPool->Update();
    view->mViewPort->EndView();
    EndPicture(cPresentationView::kScreenView);
}

// Copies the picture on the screen into a texture.
void cRenderManager::SavePicture()
{
    int width = mRenderWidth;
    int height = mRenderHeight;
    mSavedPictureShape = SHAPE_create(width, height, 32, 0, 0, 0x100, 0, 0);
    int size = SHAPE_createsize(width, height, 32, 15, 0, 0, 0);
    if (mSavedPictureShape) {
        DCStoreRange(mSavedPictureShape, size);
        mSavedPictureShape->type = GSH_ARGB_8888;
        mSavedPictureShape->swizzled = 1;
        mSavedPicture = new EAGL::TAR(mSavedPictureShape);
        if (mSavedPicture) {
            mpTargets->mpContext->EXTENSION_OBJ.SetEFBCopy(0, 0, mRenderWidth, mRenderHeight, width, height,
                                                          GX_TF_RGBA8, 0);
            mpTargets->mpContext->EXTENSION_OBJ.GetEFBAsTAR(mSavedPicture, false, true, false);
        }
    }
}

// Draws the saved picture over the whole screen.
void cRenderManager::DrawSavedPicture()
{
    if (mSavedPictureShape && mSavedPicture) {
        BeginPicture(cPresentationView::kScreenView);
        cPresentationView* view = GetDefaultView();
        view->mViewPort->SetOrthographicScreenSpace(0.0f, 200.0f);
        view->mViewPort->BeginView();
        COORD2 corners[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
        COORD2 textureCorners[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
        cFloatColor white(1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        mClientPool->ResetQueues();
        DrawStamp(mSavedPicture, corners, textureCorners, 0, white);
        mClientPool->Update();
        view->mViewPort->EndView();
        EndPicture(cPresentationView::kScreenView);
    }
}

// Frees the saved picture.
void cRenderManager::ReleaseSavedPicture()
{
    if (mSavedPictureShape) {
        delete mSavedPictureShape;
        mSavedPictureShape = 0;
    }
    if (mSavedPicture) {
        delete mSavedPicture;
        mSavedPicture = 0;
    }
}

// Shows a message about the disc or the console in the middle of a black screen.
void cRenderManager::ShowMessage(const unsigned short* message, int drawLines)
{
    BeginPicture(cPresentationView::kScreenView);
    cPresentationView* view = GetDefaultView();
    view->mViewPort->SetOrthographicScreenSpace(0.0f, 200.0f);
    view->mViewPort->BeginView();
    mClientPool->ResetQueues();
    view->SetBackgroundColour(0);
    view->Clear();
    mClientPool->Update();
    if (drawLines)
        DrawMovingLines();
    const float x = 0.5f;
    const float y = 0.5f;
    DrawText(x, y, message, 1, cAssetManager::kReservedFont);
    view->mViewPort->EndView();
    EndPicture(cPresentationView::kScreenView);
}

// The lines behind a message: two points for each of up to 25 lines, the oldest given up first.
extern COORD2 lbl_8068E380[50];
// How far each of the newest line's coordinates moves in a picture.
extern float lbl_8061FF14;
extern float lbl_8061FF18;
extern float lbl_8061FF1C;
extern float lbl_8061FF20;
// How many points are in use, where the newest line's are, and whether there is no line yet.
extern int lbl_8061FF24;
extern int lbl_8061FF28;
extern int lbl_8061FF2C;
// The red and green the lines are drawn in.
extern float lbl_8061FF30;
extern float lbl_8061FF34;

// Moves one coordinate of a line's end. It turns back at either edge.
void MoveLineEnd(float& position, float& speed, float from, float high, float low)
{
    position = from + speed;
    if (position > high) {
        speed = -speed;
        position = high;
    }
    if (position < low) {
        speed = -speed;
        position = low;
    }
}

// Draws the last 25 places of a line that bounces around the screen, and moves it on. The colour
// changes each time the points have been gone through.
void cRenderManager::DrawMovingLines()
{
    EAGL::DrawGouraud draw;
    draw.Init();
    const float left = 50.0f;
    const float right = 300.0f;
    const float top = 50.0f;
    const float bottom = 300.0f;
    if (lbl_8061FF2C) {
        lbl_8068E380[0].x = 60.0f;
        lbl_8068E380[0].y = 60.0f;
        lbl_8068E380[1].x = 80.0f;
        lbl_8068E380[1].y = 250.0f;
        lbl_8061FF2C = 0;
    }
    if (lbl_8061FF28 == 0) {
        float shade = (rand() % 128) * (1.0f / 256.0f);
        lbl_8061FF30 = shade + 0.5f;
        lbl_8061FF34 = 1.0f - shade;
    }
    unsigned int colour = cFloatColor(lbl_8061FF30, lbl_8061FF34, 0.0f, 1.0f, 1.0f).PackRgba();
    int index = (lbl_8061FF28 - lbl_8061FF24 + 50) % 50;
    for (int i = 0; i < lbl_8061FF24; i += 2) {
        COORD4 corners[2];
        corners[0].x = lbl_8068E380[index].x;
        corners[0].y = lbl_8068E380[index].y;
        corners[0].z = -1.0f;
        corners[0].w = 0.0f;
        corners[1].x = lbl_8068E380[index + 1].x;
        corners[1].y = lbl_8068E380[index + 1].y;
        corners[1].z = -1.0f;
        corners[1].w = 0.0f;
        draw.Begin(EAGL::PT_LINELIST);
        draw.AddVertex(corners[0], colour);
        draw.AddVertex(corners[1], colour);
        draw.End();
        index += 2;
        if (index >= 50)
            index = 0;
    }
    draw.Flush();
    int newest = lbl_8061FF28;
    lbl_8061FF24 = MAX(newest, lbl_8061FF24);
    lbl_8061FF28 += 2;
    if (lbl_8061FF28 >= 50)
        lbl_8061FF28 = 0;
    MoveLineEnd(lbl_8068E380[lbl_8061FF28].x, lbl_8061FF14, lbl_8068E380[newest].x, right, left);
    MoveLineEnd(lbl_8068E380[lbl_8061FF28].y, lbl_8061FF18, lbl_8068E380[newest].y, bottom, top);
    MoveLineEnd(lbl_8068E380[lbl_8061FF28 + 1].x, lbl_8061FF1C, lbl_8068E380[newest + 1].x, right, left);
    MoveLineEnd(lbl_8068E380[lbl_8061FF28 + 1].y, lbl_8061FF20, lbl_8068E380[newest + 1].y, bottom, top);
}

// Each screen below unpacks its picture, puts it on the screen three times so that every buffer the
// console shows holds it, and frees it. The picture stays up until something else is drawn.

// Shows the picture on the way from the menus into a game.
void cRenderManager::ShowGameLoadingScreen()
{
    char archiveName[256];
    char pictureName[256];
    mLoadingScreens.GetGameScreen(archiveName, 256, pictureName, 256);
    void* archive = LoadResource(archiveName, 0x500, 14, 0);
    const void* packed = BIG_entrydata(archive, pictureName);
    int size = unpacksizez(packed);
    SHAPEFILE* shapes = (SHAPEFILE*)MEM_alloc("game->fe loading scr", size, 0x500);
    unpackz(packed, shapes);
    ReleaseResourceArchiveBuffer(archive, 14);
    DCStoreRange(shapes, size);
    EAGL::RenderContextExtension::SetScreenClearOptimization(false);
    lbl_8061FF38 = TIMER_getticks();
    EAGL::TAR* texture = new EAGL::TAR(INLINESHAPE_pointer(shapes, 0));
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->BeginPicture(cPresentationView::kScreenView);
    lbl_8061FEDC->EndPicture(cPresentationView::kScreenView);
    delete texture;
    MEM_free(shapes);
}

// Shows the picture on the way from a game back to the menus.
void cRenderManager::ShowFrontendLoadingScreen()
{
    char archiveName[256];
    char pictureName[256];
    mLoadingScreens.GetFrontendScreen(archiveName, 256, pictureName, 256);
    void* archive = LoadResource(archiveName, 0x500, 14, 0);
    const void* packed = BIG_entrydata(archive, pictureName);
    int size = unpacksizez(packed);
    SHAPEFILE* shapes = (SHAPEFILE*)MEM_alloc("game->fe loading scr", size, 0x500);
    unpackz(packed, shapes);
    ReleaseResourceArchiveBuffer(archive, 14);
    DCStoreRange(shapes, size);
    EAGL::RenderContextExtension::SetScreenClearOptimization(false);
    EAGL::TAR* texture = new EAGL::TAR(INLINESHAPE_pointer(shapes, 0));
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->BeginPicture(cPresentationView::kScreenView);
    lbl_8061FEDC->EndPicture(cPresentationView::kScreenView);
    delete texture;
    MEM_free(shapes);
}

// Shows the first picture after the console starts the game.
void cRenderManager::ShowBootScreen()
{
    char archiveName[256];
    char pictureName[256];
    mLoadingScreens.GetBootScreen(archiveName, 256, pictureName, 256);
    void* archive = LoadResource(archiveName, 0x500, 14, 0);
    const void* packed = BIG_entrydata(archive, pictureName);
    int size = unpacksizez(packed);
    SHAPEFILE* shapes = (SHAPEFILE*)MEM_alloc("firstscr tex", size, 0x500);
    unpackz(packed, shapes);
    ReleaseResourceArchiveBuffer(archive, 14);
    DCStoreRange(shapes, size);
    EAGL::RenderContextExtension::SetScreenClearOptimization(false);
    EAGL::TAR* texture = new EAGL::TAR(INLINESHAPE_pointer(shapes, 0));
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    lbl_8061FEDC->BeginPicture(cPresentationView::kScreenView);
    lbl_8061FEDC->EndPicture(cPresentationView::kScreenView);
    delete texture;
    MEM_free(shapes);
    lbl_8061FF3C = TIMER_getticks();
}

// Draws the bar over what is on the screen. Its picture is loaded the first time.
void cRenderManager::DrawLoadingProgress(int bar, float progress)
{
    if (!mLoadingBarShapes) {
        char name[64] = "";
        sprintf(name, "misc/textures/grad.%s", "gsh");
        mLoadingBarShapes = LoadResource(name, 0x400, 14, 0);
        mLoadingBarTexture = new EAGL::TAR(INLINESHAPE_pointer(mLoadingBarShapes, 0));
    }
    if (mLoadingBar == bar) {
        static int startTime = TIMER_getticks();
        ReportDebugMessage("DrawLoadingProgress: %d, %.3f @ %.3f seconds\n", bar, progress,
                    (float)(TIMER_getticks() - startTime) / (float)TIMER_getfrequency());
        EAGL::TAR* texture = mLoadingBarTexture;
        if (progress > 1.0f)
            progress = 1.0f;
        if (progress < 0.0f)
            progress = 0.0f;
        lbl_8061FEDC->DrawTexture(texture, mLoadingBarLeft, mLoadingBarTop, mLoadingBarWidth * progress,
                                  mLoadingBarHeight, 0, 0);
    }
}

// Places the loading bar.
void cRenderManager::SetLoadingBarArea(float left, float top, float width, float height)
{
    mLoadingBarLeft = left;
    mLoadingBarTop = top;
    mLoadingBarWidth = width;
    mLoadingBarHeight = height;
}

// Nothing is done as a loading bar comes and goes.
void cRenderManager::StartLoadingBar(int)
{
}

void cRenderManager::FinishLoadingBar(int)
{
}

// The argument is not used.
void cRenderManager::Unk80316BC0(int)
{
    mUnk200 = 1;
}

// Watches the console's reset button and disc drive from now on, sixty times a second.
extern "C" void StartResetPolling()
{
    SYNCTASK_add(PollPlatformResetAndDrive, 1, 0);
}

// Whether two places on the ground are closer than this.
static inline bool IsWithin(float x, float z, float centreX, float centreZ, float radius)
{
    return (x - centreX) * (x - centreX) + (z - centreZ) * (z - centreZ) < radius * radius;
}

// Whether a place on the field is within ten feet of a base. The field is measured in inches, with
// home plate at the origin.
bool IsNearBase(const COORD3& position)
{
    const float radius = 120.0f;
    const float basePath = 1080.0f;
    if (IsWithin(position.x, position.z, basePath, 0.0f, radius))
        return true;
    if (IsWithin(position.x, position.z, 0.0f, basePath, radius))
        return true;
    if (IsWithin(position.x, position.z, basePath, basePath, radius))
        return true;
    return IsWithin(position.x, position.z, 0.0f, 0.0f, radius);
}

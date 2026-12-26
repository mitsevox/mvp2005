// rendermanager.cpp: starting and ending a picture, what is drawn over it, the loading screens, and the
// variables that the game shares with its loaded models. Built inside render_all.cpp; the file name is ours.
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/audio/sndmixer.h"
#include "common/camera/cameraview.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/inifile.h"
#include "common/render/actorrenderclient.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "common/render/stadiumrender.h"
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/eventnametable.h"
#include "eagl/irradiance.h"
#include "eagl/printmessage.h"
#include "eagl/rendercontext.h"
#include "eagl/singledraw.h"
#include "eagl/skeleton.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "eagl/tevstage.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmath.h"
#include "realcore/realsystem/inittmr.h"
#include "realgraph/realfont/font.h"
#include "realgraph/realshape/shape.h"
#include "unk/platformruntime.h"
#include <stdio.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern "C" {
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
// The other name the models use for the picture on the stadium's big screen.
const char* gScreenBufferTextureName = "ScreenBufferTar";

// Switches of the debug menu: no flat pictures, no lines, the part of the screen that every television
// shows, and the pictures of the bases.
bool gHideFlatPictures = false;
bool gHideLines = false;
bool gDrawXboxSafeZone = false;
bool gDrawPiPWindows = true;

// Where the light on the players comes from.
COORD3 LocalLightDirection = {50.0f, 400.0f, 50.0f};

// Set in the debug menu to stop waiting for the television's refresh.
bool gForceVSyncOff = false;

// What a loaded model can read (see FindRenderVariable).
COORD3 ReferenceTriangle[3] = {
    {-6000.0f, 0.5f, -6000.0f}, {30000.0f, 0.5f, -6000.0f}, {-6000.0f, 0.5f, 30000.0f}
};

// What a texture is drawn over the screen with, and the view it is drawn through.
EAGL::DrawTextured* gFullScreenDraw = 0;
EAGL::ViewPort* gFullScreenView = 0;

cRenderManager* gRenderManager = 0;

// More that a loaded model can read. PalletMatrix is where the skeleton that is being drawn is.
COORD4 EnvmapColour = {0.0f, 0.0f, 0.0f, 0.25f};
COORD4 field_detail_control = {80.0f, 2400.0f, 4.0f, 64.0f};
struct {
    EAGL::Transform* mBones;
    float mScale; // nothing of ours reads it
} PalletMatrix = {EAGLAnimationBuffer, 1.0f};

// A line of the debug menu, and a word that nothing uses.
bool gDrawDMABufferInfo = false;
int gUnusedDMABufferWord = 0;

// Whether the pictures were last told not to wait for the television's refresh.
bool gIsVSyncOff = false;

// The speech library's events, which a loaded file can also name.
EAGLAnim::EventNameTable gEventNames;

// How the triangles of each kind of thing are drawn. The names without one of EA's have no use in a
// loaded model.
EAGL::GeoPrimState translucent_state __attribute__((aligned(16)));
EAGL::GeoPrimState model_gifstate_tristript __attribute__((aligned(16)));
EAGL::GeoPrimState gBlendedListState __attribute__((aligned(16)));
EAGL::GeoPrimState jumbo_state __attribute__((aligned(16)));
EAGL::GeoPrimState gifstate_tristrip __attribute__((aligned(16)));
EAGL::GeoPrimState gPlainListState __attribute__((aligned(16)));
EAGL::GeoPrimState gifstate_tristript __attribute__((aligned(16)));
EAGL::GeoPrimState gTexturedListState __attribute__((aligned(16)));
EAGL::GeoPrimState gCutoutStripState __attribute__((aligned(16)));
EAGL::GeoPrimState gCutoutListState __attribute__((aligned(16)));

// Lights that nothing reads: four that fall from everywhere and four sets for the flags.
EAGL::Irradiance gUnusedIrradiances[4] __attribute__((aligned(16)));
cFlagLightBlock gUnusedFlagLights[4];

// The light on the flags.
cFlagLightBlock FlagLightBlock;

// The colours of a model that has none.
EAGL::Colour defaultColours[52];

EAGL::GeoPrimState sky_state __attribute__((aligned(16)));
EAGL::GeoPrimState TextureAndProjectiveShadowState __attribute__((aligned(16)));
EAGL::GeoPrimState glower_state __attribute__((aligned(16)));
EAGL::GeoPrimState projective_shadow2_state __attribute__((aligned(16)));
EAGL::GeoPrimState clip_texture_blend_state __attribute__((aligned(16)));
EAGL::GeoPrimState line_no_depth_write_state __attribute__((aligned(16)));
EAGL::GeoPrimState stadium_state __attribute__((aligned(16)));
EAGL::GeoPrimState env_state __attribute__((aligned(16)));
EAGL::GeoPrimState crowd_state __attribute__((aligned(16)));

// The light that falls on the players from the stadium around them.
EAGL::Irradiance gStadiumIrradiance;

EAGL::TAR SphereMap;

// The colour of the players' shadows.
COORD4 gShadowColour = gZeroCoord4;

// What the models' draw code reads: matrices, colours, and where the camera is and looks.
extern COORD4 GlobalDiffuse;
extern COORD4 camera_position;
extern COORD4 eye_vector;
extern COORD4 eye_vector1;
extern COORD4 eye_vector2;
extern COORD4 eye_vector3;

extern EAGL::Transform TextureProjectionMatrix;

// The fonts' EAGL driver.
namespace EAGL {
extern FONTDRIVER EAGLdriver;
extern FONTDRIVEREXT EAGLdriverext;
}

void AllocateResourceTagStore();
void DrawTextureAtPixel(EAGL::TAR* texture, int x, int y, int width, int height, unsigned int colour);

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

// Releases the resources attached to this target when its owning array is destroyed.
RenderTargetBuffers::~RenderTargetBuffers()
{
    Release();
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

// Reuses the target's capture texture for each framebuffer copy.
void RenderTargetBuffers::CaptureFramebuffer()
{
    CopyFramebuffer(mpCaptureTexture);
}

// Copies the corner of the screen that is the size of the texture.
void RenderTargetBuffers::CopyFramebuffer(EAGL::TAR* texture)
{
    gRenderManager->GetRenderContext()->EXTENSION_OBJ.SetEFBCopy(0, 0, mWidth, mHeight, mWidth, mHeight,
                                                                 GX_TF_RGBA8, 0);
    gRenderManager->GetRenderContext()->EXTENSION_OBJ.GetEFBAsTAR(texture, false, true, false);
}

// The first one made becomes the manager.
cRenderManager::cRenderManager()
    : mSavedPictureShape(0), mSavedPicture(0), mClientPool(0), mDepthWrites(1), mUnk64(1), mUnk200(1)
{
    gStadiumIrradiance.Clear();
    mShapeDraw = 0;
    mDisableFog = 0;
    mUnk1FC = 0;
    if (!gRenderManager)
        gRenderManager = this;
    mPiPDraw = 0;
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
    if (gRenderManager) {
        delete gRenderManager;
        gRenderManager = 0;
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

// Asks the screen rather than the setting kept here.
int cRenderManager::GetDepthWrites()
{
    bool enable = false;
    mpTargets->mpContext->GetZWritesEnable(enable);
    return enable;
}

// Allocates and marks the requested range before returning it to the render device.
extern "C" void* AllocateRenderMemory(unsigned int size, const char* name)
{
    void* memory = MEM_alloc(name, size, 0);
    MEM_fill(memory, 0xCC55CC55u, size);
    return memory;
}

// Marks the full allocation before releasing it, using the size stored by the memory manager.
extern "C" void FreeRenderMemory(void* memory, unsigned int)
{
    MEM_fill(memory, 0xDD55DD55u, MEM_getblocksize(memory));
    MEM_free(memory);
}

// Finds a variable that a file being loaded names.
void* FindRenderVariable(const char* name, bool& found)
{
    found = true;
    void* value = 0;
    if (strcmp(name, "EAGL::ViewPort::gpModelViewMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelViewMatrix;
    if (strcmp(name, "EAGL::ViewPort::gpModelMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelMatrix;
    if (strcmp(name, "EAGL::ViewPort::gpModelViewProjectionMatrix") == 0)
        value = (void*)EAGL::ViewPort::gpModelViewProjectionMatrix;
    if (strcmp(name, "gifstate_tristrip") == 0)
        value = &gifstate_tristrip;
    if (strcmp(name, "gifstate_tristript") == 0)
        value = &gifstate_tristript;
    if (strcmp(name, "model_gifstate_tristript") == 0)
        value = &model_gifstate_tristript;
    if (strcmp(name, "jumbo_state") == 0)
        value = &jumbo_state;
    if (strcmp(name, "EAGLAnimationBuffer") == 0)
        value = EAGLAnimationBuffer;
    if (strcmp(name, "EAGL::defaultColours") == 0)
        value = defaultColours;
    if (strcmp(name, "stadium_state") == 0)
        value = &stadium_state;
    if (strcmp(name, "glower_state") == 0)
        value = &glower_state;
    if (strcmp(name, "projective_shadow2_state") == 0)
        value = &projective_shadow2_state;
    if (strcmp(name, "clip_texture_blend_state") == 0)
        value = &clip_texture_blend_state;
    if (strcmp(name, "line_no_depth_write_state") == 0)
        value = &line_no_depth_write_state;
    if (strcmp(name, "translucent_state") == 0)
        value = &translucent_state;
    if (strcmp(name, "env_state") == 0)
        value = &env_state;
    if (strcmp(name, "sky_state") == 0)
        value = &sky_state;
    if (strcmp(name, "TextureAndProjectiveShadowState") == 0)
        value = &TextureAndProjectiveShadowState;
    if (strcmp(name, "camera_position") == 0)
        value = &camera_position;
    if (strcmp(name, "field_detail_control") == 0)
        value = &field_detail_control;
    if (strcmp(name, "eye_vector1") == 0)
        value = &eye_vector1;
    if (strcmp(name, "eye_vector2") == 0)
        value = &eye_vector2;
    if (strcmp(name, "eye_vector3") == 0)
        value = &eye_vector3;
    if (strcmp(name, "GlobalDiffuse") == 0)
        value = &GlobalDiffuse;
    if (strcmp(name, "SphereMap") == 0)
        value = &SphereMap;
    static EAGL::GeoPrimState InstanceState;
    if (strcmp(name, "InstanceState") == 0)
        value = &InstanceState;
    if (strcmp(name, "ReferenceTriangle") == 0)
        value = ReferenceTriangle;
    static MATRIX4 MVMatrix;
    if (strcmp(name, "MVMatrix") == 0)
        value = &MVMatrix;
    if (strcmp(name, "PalletMatrix") == 0)
        value = &PalletMatrix;
    static COORD4 Weights[20];
    if (strcmp(name, "Weights") == 0)
        value = Weights;
    if (strcmp(name, "spectexture") == 0)
        value = lbl_8061E978->GetSpecularTexture();
    if (strcmp(name, "EnvmapColour") == 0)
        value = &EnvmapColour;
    if (strcmp(name, "gShadowColour") == 0)
        value = &gShadowColour;
    if (strcmp(name, "texture_refl") == 0) {
        SHAPE* shape = lbl_8061E978->FindStadiumShape("refl");
        value = new EAGL::TAR(shape);
    }
    if (strcmp(name, "texture_fdtl") == 0) {
        SHAPE* shape = lbl_8061E978->FindStadiumShape("fdtl");
        value = new EAGL::TAR(shape);
    }
    if (strcmp(name, "ProjectiveTextureTAR") == 0)
        return gRenderManager->GetTextureTarget(0).GetTexture();
    if (strcmp(name, "LocalLightDirection") == 0)
        return &LocalLightDirection;
    if (strcmp(name, "TextureProjectionMatrix") == 0) {
        TextureProjectionMatrix.BuildIdentity();
        return &TextureProjectionMatrix;
    }
    if (strcmp(name, gScreenBufferTextureName) == 0 || strcmp(name, "JumbotronTAR") == 0)
        value = lbl_8061E978->GetJumbotronTexture();
    if (strcmp(name, "JumbotronTextureScaleFactors") == 0)
        value = &JumbotronTextureScaleFactors;
    if (strcmp(name, "eye_vector") == 0)
        value = &eye_vector;
    if (strcmp(name, "FlagLightBlock") == 0)
        value = &FlagLightBlock;
    if (strcmp(name, "eye_position") == 0)
        value = &camera_position;
    int event;
    if (gEventNames.GetEventIndex(name, &event))
        value = (void*)event;
    if (!value)
        found = false;
    return value;
}

// Nothing is done around a shadow in this build.
void cRenderManager::BeginShadow()
{
}

void cRenderManager::EndShadow()
{
}

// Nor when the size of the picture is set.
void cRenderManager::Unk80312DA8()
{
}

void cRenderManager::Unk80312DAC(int)
{
}

// Sets up how everything is drawn, and the lights on the flags.
void cRenderManager::RegisterRenderStates()
{
    gCutoutListState.SetShading(EAGL::S_GOURAUD);
    gCutoutListState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    gCutoutListState.SetTextureEnable(true);
    gCutoutListState.SetAlphaTestEnable(true);
    gCutoutListState.SetAlphaCompareValue(32);
    gCutoutListState.SetAlphaTestMethod(EAGL::ATM_GEQUAL);

    gCutoutStripState.SetShading(EAGL::S_GOURAUD);
    gCutoutStripState.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    gCutoutStripState.SetTextureEnable(true);
    gCutoutStripState.SetAlphaTestEnable(true);
    gCutoutStripState.SetAlphaCompareValue(32);
    gCutoutStripState.SetAlphaTestMethod(EAGL::ATM_GEQUAL);

    stadium_state.SetShading(EAGL::S_GOURAUD);
    stadium_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    stadium_state.SetTextureEnable(true);
    stadium_state.SetAlphaTestEnable(true);
    stadium_state.SetAlphaCompareValue(32);
    stadium_state.SetAlphaBlendMode(EAGL::ABM_BLEND);
    stadium_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);
    stadium_state.SetAlphaTestMethod(EAGL::ATM_GEQUAL);
    stadium_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    glower_state.SetShading(EAGL::S_GOURAUD);
    glower_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    glower_state.SetTextureEnable(true);
    glower_state.SetAlphaTestEnable(false);
    glower_state.SetAlphaCompareValue(0);
    glower_state.SetAlphaBlendMode(EAGL::ABM_ADD);
    glower_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    projective_shadow2_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    projective_shadow2_state.SetTextureEnable(true);
    projective_shadow2_state.SetAlphaTestEnable(true);
    projective_shadow2_state.SetAlphaBlendMode(EAGL::ABM_SUBTRACT);
    projective_shadow2_state.SetDepthTestMethod(EAGL::DTM_LEQUAL);
    projective_shadow2_state.SetAlphaTestMethod(EAGL::ATM_ALWAYS);
    projective_shadow2_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    clip_texture_blend_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    clip_texture_blend_state.SetTextureEnable(true);
    clip_texture_blend_state.SetAlphaTestEnable(true);
    clip_texture_blend_state.SetAlphaBlendMode(EAGL::ABM_OFF);
    clip_texture_blend_state.SetAlphaCompareValue(63);
    clip_texture_blend_state.SetTransparencyMethod(EAGL::TM_OPAQUE);

    line_no_depth_write_state.SetPrimitiveType(EAGL::PT_LINELIST);
    line_no_depth_write_state.EXTENSION_OBJ.SetZWritesEnable(false);
    line_no_depth_write_state.SetDepthTestMethod(EAGL::DTM_ALWAYS);
    line_no_depth_write_state.SetTransparencyMethod(EAGL::TM_ALPHA);
    line_no_depth_write_state.SetAlphaBlendMode(EAGL::ABM_ADD);
    line_no_depth_write_state.SetAlphaTestEnable(false);

    env_state.SetShading(EAGL::S_GOURAUD);
    env_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    env_state.SetTextureEnable(true);
    env_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);

    sky_state.SetTextureEnable(true);
    sky_state.SetAlphaBlendMode(EAGL::ABM_BLEND);
    sky_state.SetAlphaTestEnable(false);
    sky_state.SetAlphaTestMethod(EAGL::ATM_GREATER);
    sky_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    sky_state.SetDepthTestMethod(EAGL::DTM_ALWAYS);

    TextureAndProjectiveShadowState.SetTextureEnable(true);
    TextureAndProjectiveShadowState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    TextureAndProjectiveShadowState.SetAlphaTestEnable(true);
    TextureAndProjectiveShadowState.SetAlphaTestMethod(EAGL::ATM_GREATER);
    TextureAndProjectiveShadowState.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    TextureAndProjectiveShadowState.SetDepthTestMethod(EAGL::DTM_ALWAYS);

    translucent_state.SetShading(EAGL::S_GOURAUD);
    translucent_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    translucent_state.SetTextureEnable(true);
    translucent_state.SetDepthTestMethod(EAGL::DTM_GEQUAL);
    translucent_state.SetTransparencyMethod(EAGL::TM_ALPHA);

    model_gifstate_tristript.SetShading(EAGL::S_GOURAUD);
    model_gifstate_tristript.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    model_gifstate_tristript.SetTextureEnable(true);
    model_gifstate_tristript.SetAlphaTestEnable(true);
    model_gifstate_tristript.SetTransparencyMethod(EAGL::TM_ALPHA);
    model_gifstate_tristript.SetAlphaBlendMode(EAGL::ABM_BLEND);

    gBlendedListState.SetShading(EAGL::S_GOURAUD);
    gBlendedListState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    gBlendedListState.SetTextureEnable(true);
    gBlendedListState.SetAlphaTestEnable(true);
    gBlendedListState.SetTransparencyMethod(EAGL::TM_ALPHA);
    gBlendedListState.SetAlphaBlendMode(EAGL::ABM_BLEND);

    jumbo_state.SetShading(EAGL::S_GOURAUD);
    jumbo_state.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    jumbo_state.SetTextureEnable(true);
    jumbo_state.SetAlphaTestEnable(false);
    jumbo_state.SetTransparencyMethod(EAGL::TM_OPAQUE);
    jumbo_state.SetAlphaBlendMode(EAGL::ABM_OFF);

    gifstate_tristrip.SetShading(EAGL::S_GOURAUD);
    gifstate_tristrip.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);

    gPlainListState.SetShading(EAGL::S_GOURAUD);
    gPlainListState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);

    gifstate_tristript.SetShading(EAGL::S_GOURAUD);
    gifstate_tristript.SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    gifstate_tristript.SetTextureEnable(true);

    gTexturedListState.SetShading(EAGL::S_GOURAUD);
    gTexturedListState.SetPrimitiveType(EAGL::PT_TRIANGLELIST);
    gTexturedListState.SetTextureEnable(true);

    EAGL::GeoPrimState* state = &crowd_state;
    EAGL::DynamicLoader::RegisterVar("crowd_state", state);
    state->SetShading(EAGL::S_GOURAUD);
    state->SetPrimitiveType(EAGL::PT_TRIANGLESTRIP);
    state->SetTextureEnable(true);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetTransparencyMethod(EAGL::TM_OPAQUE);
    state->SetAlphaTestMethod(EAGL::ATM_GREATER);
    state->SetAlphaTestEnable(true);
    state->SetAlphaCompareValue(200);

    COORD4 white = {1.0f, 1.0f, 1.0f, 1.0f};
    COORD4 first = {-0.301511347f, -0.301511347f, 0.301511347f, 1.0f};
    FlagLightBlock.SetLight(0, first, white);
    COORD4 second = {0.301511347f, 0.301511347f, 0.301511347f, 1.0f};
    FlagLightBlock.SetLight(1, second, white);
    COORD4 third = {-0.901511371f, 0.901511371f, -0.901511371f, 1.0f};
    FlagLightBlock.SetLight(2, third, white);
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
        gRenderManager->GetRenderContext()->EXTENSION_OBJ.SetRenderMode(GXNtsc480Prog, 16);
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

// Turns the ballpark's fog on, if it has any, or off.
void cRenderManager::SetFog(int enable)
{
    cBeastStadiumRender* settings = cBeastStadiumRender::Get();
    ::SetFog(settings->GetFog(), settings->IsFogEnabled() && enable);
}

// Lets go of everything Init made, and of the loading bar.
cRenderManager::~cRenderManager()
{
    RestoreScreenClear();
    if (mPiPDraw) {
        delete mPiPDraw;
        mPiPDraw = 0;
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
    mpTargets->mpContext->DeleteViewPort(gFullScreenView);
    gFullScreenView = 0;
    if (gFullScreenDraw) {
        delete gFullScreenDraw;
        gFullScreenDraw = 0;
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
    mClientPool = gRenderClientPool;
    AllocateResourceTagStore();
    cCameraView* camera = new ((cMemHeap*)0) cCameraView(0);
    GetDefaultView()->mCameraView = camera;
    mPiPDraw = new EAGL::DrawGouraud;
    mPiPDraw->Init();
    EAGL::GeoPrimState* state = mPiPDraw->GetState();
    state->SetAlphaTestEnable(true);
    state->SetAlphaTestMethod(EAGL::ATM_ALWAYS);
    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->EXTENSION_OBJ.SetZWritesEnable(true);
    mPiPDraw->SetState(*state);
    gFullScreenDraw = new EAGL::DrawTextured;
    gFullScreenDraw->Init();
    gFullScreenView = mpTargets->mpContext->NewViewPort();
}

// Makes the first texture the game can draw into, 128 pixels a side.
void cRenderManager::CreateTextureTarget()
{
    mpTargets->mTextureTargets[0].Create(128, 128, 32, 0, 0);
    if (mpTargets->mTextureTargets[0].GetTexture())
        mpTargets->mTextureTargets[0].GetTexture()->SetClampMode(EAGL::CM_CLAMP);
}

// Releases the first framebuffer target during graphics teardown.
void cRenderManager::ReleaseTextureTarget()
{
    mpTargets->mTextureTargets[0].Release();
}

// Also reads three settings of mvp.ini, which this game never finds: all three are off.
void cRenderManager::LoadReservedFont()
{
    lbl_8061E978->LoadFont(cAssetManager::kReservedFont);
    mDisableFog = lbl_80621580->GetInt("disable_fog", 0);
    gMirroringOff = lbl_80621580->GetInt("MirrorTest", 0);
    if (lbl_80621580->IsOn("show_xbox_safe_zone"))
        gDrawXboxSafeZone = true;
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
        if (gForceVSyncOff != gIsVSyncOff) {
            gIsVSyncOff = gForceVSyncOff;
            mpTargets->mpContext->SetSyncToVBL(!gForceVSyncOff);
            ReportDebugMessage("%d Switching it\n", lbl_8061E9F4);
        }
    }
}

// Expresses the glyph rectangle's height as a fraction of the current render height.
float cRenderManager::MeasureTextHeightFraction(const unsigned char* text) const
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    FONT_getrect8(lbl_8061E978->GetReservedFont(), text, &x, &y, &width, &height);
    return height / mRenderHeight;
}

// Expresses the glyph rectangle's width as a fraction of the current render width.
float cRenderManager::MeasureTextWidthFraction(const unsigned char* text) const
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    FONT_getrect8(lbl_8061E978->GetReservedFont(), text, &x, &y, &width, &height);
    return width / mRenderWidth;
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
    const unsigned int width = gRenderManager->GetTargetWidth();
    const unsigned int height = gRenderManager->GetTargetHeight();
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
    const unsigned int width = gRenderManager->GetTargetWidth();
    const unsigned int height = gRenderManager->GetTargetHeight();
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

// The default view owns the viewport used when no separate view is selected.
cPresentationView* cRenderManager::GetDefaultView()
{
    return mpTargets->mpDefaultView;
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

// Draws a texture over the screen, at once, with its position and size in pixels.
void DrawTextureAtPixel(EAGL::TAR* texture, int x, int y, int width, int height, unsigned int colour)
{
    float screenWidth;
    float screenHeight;
    gRenderManager->GetRenderContext()->GetSize(screenWidth, screenHeight);
    float left, top, viewWidth, viewHeight, nearDepth, farDepth;
    gRenderManager->GetDefaultView()->mViewPort->GetShape(left, top, viewWidth, viewHeight, nearDepth, farDepth);
    gFullScreenView->SetShape(left, top, viewWidth, viewHeight, nearDepth, farDepth);
    gFullScreenView->SetOrthographicScreenSpace(0.5f, 50.0f);
    EAGL::GeoPrimState* state = gFullScreenDraw->GetState();
    state->SetAlphaTestEnable(false);
    state->SetPrimitiveType(EAGL::PT_QUADLIST);
    state->EXTENSION_OBJ.SetZWritesEnable(false);
    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
    state->SetAlphaBlendMode(EAGL::ABM_OFF);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
    gFullScreenView->BeginView();
    gFullScreenDraw->SetTexture(texture);
    gFullScreenDraw->Begin(EAGL::PT_QUADLIST);
    COORD3 corner;
    COORD2 textureCorner;
    corner.z = -10.0f;
    corner.x = x;
    corner.y = y;
    textureCorner.x = 0.0f;
    textureCorner.y = 0.0f;
    gFullScreenDraw->AddVertex(corner, colour, textureCorner);
    corner.x = x + width;
    textureCorner.x = 1.0f;
    gFullScreenDraw->AddVertex(corner, colour, textureCorner);
    corner.y = y + height;
    textureCorner.y = 1.0f;
    gFullScreenDraw->AddVertex(corner, colour, textureCorner);
    corner.x = x;
    textureCorner.x = 0.0f;
    gFullScreenDraw->AddVertex(corner, colour, textureCorner);
    gFullScreenDraw->End();
    gFullScreenDraw->InternalFlush();
    gFullScreenView->EndView();
    EAGL::TevStage::SetPS2StyleOverBright(true, false);
}

// Nothing happens when there is no copy.
void cRenderManager::ReleaseBackBufferCopy()
{
    if (mBackBufferCopy) {
        BackBufferCopy::Release();
        mBackBufferCopy = 0;
    }
}

// Tells the ballpark's texture animations where a model keeps the offsets of its textures. The name of such a
// variable of the model ends in UVOffset, and the name of its texture stands between the first "::" and "~".
void cRenderManager::SetUpMovingTextures(EAGL::Model* model, cStadiumScoreboard*, cTPScene* scene)
{
    EAGL::Model::Variable_iterator end = model->Variable_end();
    for (EAGL::Model::Variable_iterator i = model->Variable_begin(); i.mVariable != end.mVariable; ++i.mVariable) {
        const char* name = i.mVariable->mName;
        cTextureAnims* anims = scene->mTextureAnims;
        char text[128];
        char* texture = text;
        strcpy(text, name);
        int j;
        int length = strlen(texture);
        for (j = 0; j < length; ++j) {
            if (texture[j] == ':' && j < length - 1 && texture[j + 1] == ':') {
                texture = texture + j + 2;
                break;
            }
        }
        length = strlen(texture);
        for (j = 0; j < length; ++j) {
            if (texture[j] == '~') {
                texture[j] = 0;
                break;
            }
        }
        length = strlen(name);
        int suffixLength = strlen("UVOffset");
        if (length > suffixLength && strcasecmp(&name[length - suffixLength], "UVOffset") == 0) {
            void* offset = 0;
            i.mVariable->GetModifiableValue(offset);
            anims->SetOffset(texture, (COORD2*)offset);
        }
    }
}

// Takes over the colour of the players' shadows.
void cRenderManager::SetShadowColour(const cBeastLight* light)
{
    gShadowColour = light->mPlayerShadow;
}

// How high the ground is that shadows fall on.
void cRenderManager::SetReferenceHeight(float height)
{
    ReferenceTriangle[0].y = height;
    ReferenceTriangle[1].y = height;
    ReferenceTriangle[2].y = height;
}

// Nothing is left of what it did with the model.
void LightModel(EAGL::Model*)
{
}

// Gives a small picture the shape of a diamond. The four corners are drawn first, clear but right in front of
// the camera, so nothing drawn later shows there. Then all of the rest is filled with a dark green. The
// width is not used.
void cRenderManager::DrawPiPDiamond(float, float nearPlane, float farPlane)
{
    cFloatColor tint(255, 255, 255, 0);
    EAGL::Colour colour;
    colour = tint.PackRgba();
    float halfHeight = 1.0f;
    float halfWidth = 1.0f;
    float distance = 0.5f;
    float z = -(nearPlane + distance);
    // From the bottom left corner to the top right one, without the middle.
    COORD4 points[8];
    float columns[3];
    columns[0] = -halfWidth;
    columns[1] = halfWidth;
    columns[2] = 0.0f;
    points[0].x = columns[0];
    points[0].y = -halfHeight;
    points[0].z = z;
    points[0].w = 1.0f;
    points[1].x = columns[2];
    points[1].y = -halfHeight;
    points[1].z = z;
    points[1].w = 1.0f;
    points[2].x = columns[1];
    points[2].y = -halfHeight;
    points[2].z = z;
    points[2].w = 1.0f;
    points[3].x = columns[0];
    points[3].y = 0.0f;
    points[3].z = z;
    points[3].w = 1.0f;
    points[4].x = columns[1];
    points[4].y = 0.0f;
    points[4].z = z;
    points[4].w = 1.0f;
    points[5].x = columns[0];
    points[5].y = halfHeight;
    points[5].z = z;
    points[5].w = 1.0f;
    points[6].x = columns[2];
    points[6].y = halfHeight;
    points[6].z = z;
    points[6].w = 1.0f;
    points[7].x = columns[1];
    points[7].y = halfHeight;
    points[7].z = z;
    points[7].w = 1.0f;
    // A little more to the left and at the top.
    points[0].x -= 0.01f;
    points[3].x -= 0.01f;
    points[5].x -= 0.01f;
    points[5].y += 0.01f;
    points[6].y += 0.01f;
    points[7].y += 0.01f;
    EAGL::Transform identity;
    identity.BuildIdentity();
    mPiPDraw->SetModelMatrix(identity.m);
    mPiPDraw->Begin(EAGL::PT_TRIANGLELIST);
    mPiPDraw->AddVertex(points[0], colour);
    mPiPDraw->AddVertex(points[1], colour);
    mPiPDraw->AddVertex(points[3], colour);
    mPiPDraw->AddVertex(points[1], colour);
    mPiPDraw->AddVertex(points[2], colour);
    mPiPDraw->AddVertex(points[4], colour);
    mPiPDraw->AddVertex(points[4], colour);
    mPiPDraw->AddVertex(points[7], colour);
    mPiPDraw->AddVertex(points[6], colour);
    mPiPDraw->AddVertex(points[6], colour);
    mPiPDraw->AddVertex(points[5], colour);
    mPiPDraw->AddVertex(points[3], colour);
    mPiPDraw->End();
    mPiPDraw->Flush();
    EAGL::GeoPrimState* state = mPiPDraw->GetState();
    float backZ = 1.0f - farPlane;
    state->SetDepthTestMethod(EAGL::DTM_LESS);
    mPiPDraw->SetState(*state);
    mPiPDraw->Begin(EAGL::PT_TRIANGLELIST);
    cFloatColor backTint(94, 111, 62, 255);
    EAGL::Colour backColour;
    backColour = backTint.PackRgba();
    points[5].z = backZ;
    points[0].z = backZ;
    points[2].z = backZ;
    points[7].z = backZ;
    mPiPDraw->AddVertex(points[5], backColour);
    mPiPDraw->AddVertex(points[0], backColour);
    mPiPDraw->AddVertex(points[2], backColour);
    mPiPDraw->AddVertex(points[2], backColour);
    mPiPDraw->AddVertex(points[7], backColour);
    mPiPDraw->AddVertex(points[5], backColour);
    mPiPDraw->End();
    mPiPDraw->Flush();
    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
    mPiPDraw->SetState(*state);
}

// Shows the part of the picture that an Xbox game may count on being seen: a frame that leaves out 7.5 or, on a
// screen of 720 lines, 5 percent on each side.
void cRenderManager::DrawXboxSafeZone()
{
    EAGL::DrawGouraud frame;
    frame.Init();
    const unsigned int width = gRenderManager->GetTargetWidth();
    const unsigned int height = gRenderManager->GetTargetHeight();
    float left = width * 0.075f;
    float right = width * 0.925f;
    float top = height * 0.075f;
    float bottom = height * 0.925f;
    if (height == 720) {
        left = width * 0.05f;
        right = width * 0.95f;
        top = height * 0.05f;
        bottom = height * 0.95f;
    }
    cFloatColor tint(255, 255, 255, 255);
    COORD4 corner;
    EAGL::Colour colour = tint.PackRgba();
    frame.Begin(EAGL::PT_LINESTRIP);
    corner.x = left;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    frame.AddVertex(corner, colour);
    corner.x = right;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    frame.AddVertex(corner, colour);
    corner.x = right;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    frame.AddVertex(corner, colour);
    corner.x = left;
    corner.y = bottom;
    corner.z = 0.0f;
    corner.w = 1.0f;
    frame.AddVertex(corner, colour);
    corner.x = left;
    corner.y = top;
    corner.z = 0.0f;
    corner.w = 1.0f;
    frame.AddVertex(corner, colour);
    frame.End();
    frame.Flush();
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
        const unsigned int width = gRenderManager->GetTargetWidth();
        const unsigned int height = gRenderManager->GetTargetHeight();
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
    // Two points for each of up to 25 lines, the oldest given up first.
    static COORD2 points[50];
    // How far each of the newest line's coordinates moves in a picture.
    static float speedX1 = 4.0f;
    static float speedY1 = 3.0f;
    static float speedX2 = 3.5f;
    static float speedY2 = 5.0f;
    // How many points are in use, where the newest line's are, and whether there is no line yet.
    static int count = 0;
    static int newest = 0;
    static bool isFirst = true;
    // The red and green the lines are drawn in.
    static float red = 1.0f;
    static float green = 0.5f;
    EAGL::DrawGouraud draw;
    draw.Init();
    const float left = 50.0f;
    const float right = 300.0f;
    const float top = 50.0f;
    const float bottom = 300.0f;
    if (isFirst) {
        points[0].x = 60.0f;
        points[0].y = 60.0f;
        points[1].x = 80.0f;
        points[1].y = 250.0f;
        isFirst = false;
    }
    if (newest == 0) {
        float shade = (rand() % 128) * (1.0f / 256.0f);
        red = shade + 0.5f;
        green = 1.0f - shade;
    }
    unsigned int colour = cFloatColor(red, green, 0.0f, 1.0f, 1.0f).PackRgba();
    int index = (newest - count + 50) % 50;
    for (int i = 0; i < count; i += 2) {
        COORD4 corners[2];
        corners[0].x = points[index].x;
        corners[0].y = points[index].y;
        corners[0].z = -1.0f;
        corners[0].w = 0.0f;
        corners[1].x = points[index + 1].x;
        corners[1].y = points[index + 1].y;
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
    int previous = newest;
    count = MAX(previous, count);
    newest += 2;
    if (newest >= 50)
        newest = 0;
    MoveLineEnd(points[newest].x, speedX1, points[previous].x, right, left);
    MoveLineEnd(points[newest].y, speedY1, points[previous].y, bottom, top);
    MoveLineEnd(points[newest + 1].x, speedX2, points[previous + 1].x, right, left);
    MoveLineEnd(points[newest + 1].y, speedY2, points[previous + 1].y, bottom, top);
}

// When the loading screen of a game and the start-up picture went up, in timer ticks, and a word that
// nothing uses.
int gLoadingScreenTime = 0;
int gBootScreenTime = 0;
int gUnusedScreenTime = 0;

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
    gLoadingScreenTime = TIMER_getticks();
    EAGL::TAR* texture = new EAGL::TAR(INLINESHAPE_pointer(shapes, 0));
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->BeginPicture(cPresentationView::kScreenView);
    gRenderManager->EndPicture(cPresentationView::kScreenView);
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
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->BeginPicture(cPresentationView::kScreenView);
    gRenderManager->EndPicture(cPresentationView::kScreenView);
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
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->DrawTexture(texture, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1);
    gRenderManager->BeginPicture(cPresentationView::kScreenView);
    gRenderManager->EndPicture(cPresentationView::kScreenView);
    delete texture;
    MEM_free(shapes);
    gBootScreenTime = TIMER_getticks();
}

// Restores clearing the embedded framebuffer on subsequent presentation.
void cRenderManager::RestoreScreenClear()
{
    EAGL::RenderContextExtension::SetScreenClearOptimization(true);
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
        gRenderManager->DrawTexture(texture, mLoadingBarLeft, mLoadingBarTop, mLoadingBarWidth * progress,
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

// Makes the view of a camera that stands at a point and looks at another. The third is up for the camera.
void BuildLookAt(MATRIX4* view, const COORD3* from, const COORD3* at, const COORD3* upwards)
{
    float length;
    COORD3 up = *upwards;
    COORD3 side;
    COORD3 newUp;
    COORD3 forward;
    EAGL::Transform translation;
    EAGL::Transform rotation;
    EAGL::Transform result;
    translation.BuildTranslate(-from->x, -from->y, -from->z);
    forward.x = from->x - at->x;
    forward.y = from->y - at->y;
    forward.z = from->z - at->z;
    length = sqrtf(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    forward.x /= length;
    forward.y /= length;
    forward.z /= length;
    side = CrossProduct(*upwards, forward);
    length = sqrtf(side.x * side.x + side.y * side.y + side.z * side.z);
    side.x /= length;
    side.y /= length;
    side.z /= length;
    newUp = CrossProduct(forward, side);
    length = sqrtf(newUp.x * newUp.x + newUp.y * newUp.y + newUp.z * newUp.z);
    newUp.x /= length;
    newUp.y /= length;
    newUp.z /= length;
    up = newUp; // nothing reads the copy
    rotation.m.m44[0][0] = side.x;
    rotation.m.m44[1][0] = side.y;
    rotation.m.m44[2][0] = side.z;
    rotation.m.m44[3][0] = 0.0f;
    rotation.m.m44[0][1] = newUp.x;
    rotation.m.m44[1][1] = newUp.y;
    rotation.m.m44[2][1] = newUp.z;
    rotation.m.m44[3][1] = 0.0f;
    rotation.m.m44[0][2] = forward.x;
    rotation.m.m44[1][2] = forward.y;
    rotation.m.m44[2][2] = forward.z;
    rotation.m.m44[3][2] = 0.0f;
    rotation.m.m44[0][3] = 0.0f;
    rotation.m.m44[1][3] = 0.0f;
    rotation.m.m44[2][3] = 0.0f;
    rotation.m.m44[3][3] = 1.0f;
    EAGL::Transform::PreMult(rotation, translation, result);
    *view = result.m;
}

// Nothing is done as a loading bar comes and goes.
void cRenderManager::StartLoadingBar(int)
{
}

void cRenderManager::FinishLoadingBar(int)
{
}

// Watches the console's reset button and disc drive from now on, sixty times a second.
extern "C" void StartResetPolling()
{
    SYNCTASK_add(PollPlatformResetAndDrive, 1, 0);
}

// The argument is not used.
void cRenderManager::Unk80316BC0(int)
{
    mUnk200 = 1;
}

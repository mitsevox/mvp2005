#ifndef NATIVE_RENDER_API_H
#define NATIVE_RENDER_API_H

#include "common/ai/scenes/presentationview.h"
#include "common/assetmanager/reservedfont.h"
#include "common/render/viewvolume.h"
#include "eagl/device.h"
#include "eagl/rendercontext.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "common/render/loadingscreens.h"
#include "common/render/beastlight.h"
#include "common/render/renderclientpool.h"
#include "common/render/sharedrenderclient.h"

namespace EAGL {
class Device;
class DrawGouraud;
class DynamicLoader;
class Model;
class RenderContext;
class TAR;
class TextureRenderContext;
class ViewPort;
}

// The memory for the animations being played, in bytes: the pool of EAGL's animation library.
#define ANIMATION_POOL_SIZE 0x43238

class cRenderClientPool;
class cStadiumScoreboard;
class cTPScene;
struct SHAPE;
struct SHAPEFILE;

// A texture the game draws into, such as the crowd's shadow. The game draws it in the corner of the
// screen before the picture itself, so what the screen held there is kept and put back.
class RenderTargetBuffers
{
public:
    RenderTargetBuffers();
    ~RenderTargetBuffers();
    // Makes the textures and the view that is drawn through. The last two are not used.
    int Create(unsigned int width, unsigned int height, int depth, int, int);
    int Release();
    // Keeps what the corner of the screen holds before the texture is drawn there.
    void CaptureFramebuffer();
    // Takes the finished texture from the corner of the screen and puts back what was there.
    void FinishFramebuffer();
    void CopyFramebuffer(EAGL::TAR* texture);
    EAGL::TAR* GetTexture() const { return mTexture; }
    EAGL::ViewPort* GetViewPort() const { return mViewPort; }
    EAGL::TextureRenderContext* GetContext() const { return mContext; }

private:
    EAGL::ViewPort* mViewPort;             // 0x00
    EAGL::TextureRenderContext* mContext;  // 0x04
    SHAPE* mTextureShape;                  // 0x08 the pictures the two textures are made from
    SHAPE* mCaptureShape;                  // 0x0C
    EAGL::TAR* mpCaptureTexture;           // 0x10
    EAGL::TAR* mTexture;                   // 0x14
    EAGL::TAR* mUnk18;                     // 0x18 never made, only passed on and freed

public:
    int mWidth;                            // 0x1C
    int mHeight;                           // 0x20

private:
    int mDepth;                            // 0x24 bits a pixel
};

// Holds the default view and the device's three framebuffer targets.
struct RenderDeviceTargets
{
    EAGL::Device* mpDevice;
    EAGL::RenderContext* mpContext;
    char mPad08[4]; // Unresolved.
    cPresentationView* mpDefaultView;
    RenderTargetBuffers mTextureTargets[3];

    int GetTextureWidth(int index) const { return mTextureTargets[index].mWidth; }
    int GetTextureHeight(int index) const { return mTextureTargets[index].mHeight; }
};

// A copy of the picture for the cross fade. This build only frees it and never makes it. The class
// and its one named function are EA's.
class BackBufferCopy {
public:
    static int Release();
};

class cDepthOfFieldParameters;

// The two depth of field settings the picture is between, and how far it is from one to the other.
struct cDepthOfFieldBlend
{
    void Clear();

    const cDepthOfFieldParameters* mFrom;
    const cDepthOfFieldParameters* mTo;
    float mBlend;
    const cDepthOfFieldParameters* mForced; // the debug menu's, in place of the two above
    bool mVisualize; // the debug menu's "Visualize DOF"
};

// The render manager's depth of field: the settings in use, and the shared render client the effect
// draws through. In progress.
struct cDepthOfField
{
    cDepthOfField();
    ~cDepthOfField();
    // Take the shared client, and let go of it.
    void Initialize();
    void Release();

    void SetFrom(const cDepthOfFieldParameters* parameters)
    {
        if (!parameters)
            mState.Clear();
        else
            mState.mFrom = parameters;
    }
    void SetTo(const cDepthOfFieldParameters* parameters) { mState.mTo = parameters; }
    void SetBlend(float blend) { mState.mBlend = blend; }
    // Uses these settings whatever the scripts ask for, or no longer.
    void Force(int on, const cDepthOfFieldParameters* parameters);
    bool GetVisualize() const { return mState.mVisualize; }
    void SetVisualize(bool visualize) { mState.mVisualize = visualize; }

    // Draws a texture on four points in the world.
    void DrawQuad(EAGL::TAR* texture, COORD4 textureArea, COORD3 a, COORD3 b, COORD3 c, COORD3 d,
                  const cFloatColor& color)
    {
        EAGL::Colour packed(color.PackRgba());
        if (mClient)
            mClient->AddQuad(texture, textureArea, a, b, c, d, packed);
    }
    // The same with the color already packed.
    void DrawQuad(EAGL::TAR* texture, COORD4 textureArea, COORD3 a, COORD3 b, COORD3 c, COORD3 d,
                  unsigned int packed)
    {
        if (mClient)
            mClient->AddQuad(texture, textureArea, a, b, c, d, EAGL::Colour(packed));
    }

    cSharedRenderClient* mClient;
    cDepthOfFieldBlend mState;
};

// A part of the render manager that nothing reads.
class cUnusedRenderPart
{
public:
    cUnusedRenderPart();
    virtual ~cUnusedRenderPart();

private:
    struct Entry
    {
        COORD3 mUnk0;
        COORD3 mUnkC;
    };

public:
    Entry mEntries[6];
    char mPad90[0x24]; // Never set.
    int mUnkB4;
    int mUnkB8;
    int mUnkBC;
    int mUnkC0;
    int mUnkC4;
    int mUnkC8;
    int mUnkCC;
};

// Turns the effect off.
inline void cDepthOfFieldBlend::Clear()
{
    mFrom = 0;
    mTo = 0;
    mBlend = 0.0f;
    mForced = 0;
    mVisualize = false;
}

// Called with the models of the players, the bats and the ball when they are loaded and when the ballpark's
// light changes. Does nothing in this build.
void LightModel(EAGL::Model* model);
// Makes the view of a camera that stands at a point and looks at another.
void BuildLookAt(MATRIX4* view, const COORD3* from, const COORD3* at, const COORD3* upwards);

// The part of the render manager that other libraries can call: they draw a picture of their own on
// the screen, and text in the font that is always loaded.
class cRenderManagerBase
{
public:
    virtual void BeginPicture() = 0;
    virtual void EndPicture() = 0;
    virtual cPresentationView* GetView() = 0;
    virtual void DrawText(float x, float y, const char* text, unsigned int colour) = 0;
};

// In progress. Stores render dimensions, target resources and aspect controls.
class cRenderManager : public cRenderManagerBase
{
public:
    cRenderManager();
    // For the screen, not for one of the textures.
    virtual void BeginPicture() { BeginPicture(cPresentationView::kScreenView); }
    virtual void EndPicture() { EndPicture(cPresentationView::kScreenView); }
    virtual cPresentationView* GetView() { return GetDefaultView(); }
    // Draws it in the font that is always loaded.
    virtual void DrawText(float x, float y, const char* text, unsigned int colour)
    {
        DrawColouredText(x, y, text, colour, kReservedFont);
    }
    virtual ~cRenderManager();

    static cRenderManager* Get();
    // Deletes the one manager.
    static void Destroy();
    // Starts the graphics library and makes the views.
    void Init();
    // Each unpacks a loading picture and shows it until the next one.
    void ShowBootScreen();
    void ShowGameLoadingScreen();
    void ShowFrontendLoadingScreen();
    // Draws the loading bar this full, from 0 to 1, if this is the bar being used.
    void DrawLoadingProgress(int bar, float progress);
    // What is drawn while depth writes are off lies flat over the picture.
    void DisableDepthWrites();
    void EnableDepthWrites();
    int GetDepthWrites();
    // Every picture is drawn between these two. Every caller passes 3.
    void BeginPicture(int mode);
    void EndPicture(int mode);
    // Called around the drawing of a shadow. Both do nothing in this build.
    void BeginShadow();
    void EndShadow();
    // How high the ground is that shadows fall on.
    void SetReferenceHeight(float height);
    // Takes over the colour of the players' shadows.
    void SetShadowColour(const cBeastLight* light);
    // Turns the ballpark's fog on, if it has any, or off.
    void SetFog(int enable);
    // Keep a copy of the picture that is on the screen, draw it again, and free it.
    void SavePicture();
    void DrawSavedPicture();
    void ReleaseSavedPicture();
    // Shows a message on a black screen, over moving lines if they are asked for.
    void ShowMessage(const unsigned short* message, int drawLines);
    // Places the loading bar on the screen, in fractions of its width and height.
    void SetLoadingBarArea(float left, float top, float width, float height);
    // Called when a loading bar appears and after it is full. Both do nothing in this build.
    void StartLoadingBar(int bar);
    void FinishLoadingBar(int bar);
    void SetUnusedState(int);
    // Tells the ballpark's texture animations which offsets of a model they move. The scoreboard is not used.
    void SetUpMovingTextures(EAGL::Model* model, cStadiumScoreboard* scoreboard, cTPScene* scene);
    void RestoreScreenClear();
    // Makes the texture that the shadows under the players are drawn into.
    void CreateTextureTarget();
    // Loads the font that is always there.
    void LoadReservedFont();
    void ReleaseTextureTarget();
    // Puts the picture of the game, or of a celebration, on the ballpark's big screen.
    void CaptureJumbotronPicture();
    // Change the picture between progressive scan and interlaced. The screen stays black until
    // ShowScreen.
    void SetProgressiveScan();
    void SetInterlacedScan();
    void ShowScreen();
    cPresentationView* GetDefaultView();
    float MeasureTextHeightFraction(const unsigned char* text) const;
    float MeasureTextWidthFraction(const unsigned char* text) const;
    // Draw on the screen, with positions as fractions of its width and height.
    void DrawLine(COORD2 from, COORD2 to, cFloatColor color);
    void DrawTriangle(COORD2 a, COORD2 b, COORD2 c, cFloatColor color);
    // Draw text in one of the asset manager's fonts, white or tan.
    void DrawText(float x, float y, const unsigned short* text, int white, int fontIndex);
    void DrawText(float x, float y, const char* text, int white, int fontIndex);
    void DrawColouredText(float x, float y, const char* text, unsigned int colour, int fontIndex);
    void DrawTextAtPixel(int x, int y, const char* text, int white, int fontIndex);
    // Draws a texture on its own picture, positions as fractions of the screen.
    void DrawTexture(EAGL::TAR* texture, float x, float y, float width, float height, int whole, int clear);
    void DrawSwingNumbersBox();
    // Cuts a small picture to a diamond.
    void DrawPiPDiamond(float width, float nearPlane, float farPlane);
    // Shows the part of the picture that an Xbox game may count on being seen.
    void DrawXboxSafeZone();
    EAGL::ViewPort* NewViewPort();
    void DeleteViewPort(EAGL::ViewPort* viewPort);
    // The size of what is drawn to: the screen, or a texture while one is the target.
    int GetTargetWidth() const
    {
        if (mTargetIsTexture)
            return mTextureWidth;
        return mRenderWidth;
    }
    int GetTargetHeight() const
    {
        if (mTargetIsTexture)
            return mTextureHeight;
        return mRenderHeight;
    }
    // What the camera of the picture being drawn can see.
    const cViewVolume* GetViewVolume() const { return &mViewVolume; }
    // Works that out. The argument is not used.
    void UpdateViewVolume(float) { mViewVolume.Update(); }
    // The width of the picture for the screen, in pixels.
    int GetRenderWidth() const { return mRenderWidth; }
    int GetRenderHeight() const { return mRenderHeight; }
    int GetWideAspectMode() const { return mWideAspectMode; }
    int GetWideAspectOverride() const { return mWideAspectOverride; }
    EAGL::Device* GetDevice() const { return mpTargets->mpDevice; }
    EAGL::RenderContext* GetRenderContext() const { return mpTargets->mpContext; }
    RenderTargetBuffers& GetTextureTarget(int index) { return mpTargets->mTextureTargets[index]; }
    int GetTextureTargetWidth(int index) const { return mpTargets->GetTextureWidth(index); }
    int GetTextureTargetHeight(int index) const { return mpTargets->GetTextureHeight(index); }
    cDepthOfField& GetDepthOfField() { return mDepthOfField; }
    cRenderClientPool* GetClientPool() { return mClientPool; }
    EAGL::TAR* GetBackBufferCopy() const { return mBackBufferCopy; }
    // Ask for a texture with a copy of the picture so far, and free it. This build never makes one.
    void TakeBackBufferCopy();
    void ReleaseBackBufferCopy();

    // Draw a picture of the menus.
    void DrawStamp(EAGL::TAR* image, const COORD4* area, unsigned char layer, const cFloatColor& color,
                   float x, float y, float width, float height, float angle, bool absolute,
                   bool keepsX)
    {
        mClientPool->AddTexture(image, area, x, y, width, height, layer, color, 0, angle, 0,
                                absolute, keepsX, 0);
    }
    void DrawStamp(EAGL::TAR* image, const COORD4* area, unsigned char layer, unsigned int color,
                   float x, float y, float width, float height, float angle, bool absolute,
                   bool keepsX)
    {
        mClientPool->AddTexture(image, area, x, y, width, height, layer, color, 0, angle, 0,
                                absolute, keepsX, 0);
    }
    // Have the scene drawn in place of a picture, in its turn among them.
    void DrawScene(cTPScene* scene, const COORD4* area, unsigned char layer, const cFloatColor& color,
                   float x, float y, float width, float height, float angle)
    {
        mClientPool->AddTexture(0, area, x, y, width, height, layer, color, 0, angle, scene, false,
                                false, 0);
    }
    void DrawStamp(EAGL::TAR* image, const COORD2* corners, const COORD2* textureCorners,
                   unsigned char layer, cFloatColor color, bool absolute = false,
                   bool keepsX = false)
    {
        mClientPool->AddTexture(image, corners, textureCorners, layer, color, absolute, keepsX);
    }
    // Draw a picture at a place in fractions of the screen, kept in one of the pool's lists.
    void DrawStamp(EAGL::TAR* image, const COORD4* area, COORD2 position, COORD2 size,
                   unsigned int color, float angle, unsigned char layer, int list)
    {
        mClientPool->AddTexture(image, area, position.x, position.y, size.x, size.y, layer,
                                color, list, angle, 0, false, false, 0);
    }
    // The same, made as large as the target before it is turned if scaleFirst is set.
    void DrawStamp(EAGL::TAR* image, const COORD4* area, float x, float y, float width, float height,
                   const cFloatColor& color, float angle, int scaleFirst)
    {
        mClientPool->AddTexture(image, area, x, y, width, height, 0, color, 0, angle, 0, false,
                                false, scaleFirst);
    }
    // Draw a line of text of the menus, at a position in fractions of the screen.
    void DrawText(const unsigned short* text, float x, float y, unsigned char layer,
                  unsigned int color, int font)
    {
        mClientPool->AddText(text, font, color, x, y, layer);
    }

private:
    // Sets the size of the picture and starts showing it, in progressive scan if the player chose it
    // and the television takes it.
    void SetUpScreen(int width, int height, int colourDepth, int zDepth, bool waitForRefresh);
    void RegisterRenderStates();
    // Called as the size of the picture is set, before and after the frame buffers are made. Both do
    // nothing in this build.
    void OnPictureSizeSet();
    void OnPictureDepthSet(int);
    void InitShapeDraw();
    void DrawMovingLines();

    SHAPE* mSavedPictureShape; // 0x04
    EAGL::TAR* mSavedPicture; // 0x08
    EAGL::DrawGouraud* mShapeDraw; // 0x0C what lines and triangles are drawn with
    int mShapeDrawReady;           // 0x10
    int mRenderWidth;
    int mRenderHeight;
    int mColourDepth;     // 0x1C bits a pixel
    int mUnk20;
    int mUnk24;
    int mTargetIsTexture; // 0x28
    int mTextureWidth;    // 0x2C
    int mTextureHeight;   // 0x30

public:
    int mUnk34; // 0x34 cleared when a game is loaded

private:
    RenderDeviceTargets* mpTargets;
    cRenderClientPool* mClientPool; // 0x3C what textures are drawn through

public:
    cDepthOfField mDepthOfField; // 0x40

private:
    EAGL::TAR* mBackBufferCopy; // 0x58 meant for a copy of the picture so far; always 0
    EAGL::DrawGouraud* mPiPDraw; // 0x5C what cuts a small picture to its shape
    int mDepthWrites; // 0x60 whether what is drawn is written to the depth buffer
    int mUnk64;
    cViewVolume mViewVolume; // 0x68 never set at start-up
    cUnusedRenderPart mUnusedPart; // 0x100
    EAGL::TAR* mLoadingBarTexture; // 0x1D4
    void* mLoadingBarShapes;       // 0x1D8 the file the texture is made from

public:
    int mLoadingBar; // 0x1DC the loading bar that progress is drawn for, 0 when nothing loads

private:
    float mLoadingBarLeft;   // 0x1E0
    float mLoadingBarTop;
    float mLoadingBarWidth;
    float mLoadingBarHeight;
    cLoadingScreenManager mLoadingScreens; // 0x1F0
    int mDisableFog; // 0x1F8 a setting that nothing reads
    int mUnk1FC;
    int mUnusedState;
    int mWideAspectMode;
    int mWideAspectOverride;

public:
    // What the models' draw code asks for by these names: where the picture is seen from, four
    // directions that nothing sets, what a place in the big screen's texture is multiplied by, what a
    // model's colours are multiplied by, and the matrix that lays a texture over a model.
    static COORD4 camera_position;
    static COORD4 eye_vector;
    static COORD4 eye_vector1;
    static COORD4 eye_vector2;
    static COORD4 eye_vector3;
    static COORD4 JumbotronTextureScaleFactors;
    static COORD4 GlobalDiffuse;
    static EAGL::Transform TextureProjectionMatrix;
};

extern cRenderManager* gRenderManager;
// Switches of the debug menu: no flat pictures, no lines, the part of the screen that every television
// shows, the pictures of the bases, no waiting for the television's refresh, and one that nothing reads.
extern bool gHideFlatPictures;
extern bool gHideLines;
extern bool gDrawXboxSafeZone;
extern bool gDrawPiPWindows;
extern bool gForceVSyncOff;
extern bool gDrawDMABufferInfo;
// When the loading screen of a game and the start-up picture went up, in timer ticks.
extern int gLoadingScreenTime;
extern int gBootScreenTime;
// Where the light on the players comes from, the light that falls on them from the stadium around them, and
// the picture of the stadium that shines on what is smooth.
extern COORD3 LocalLightDirection;
extern EAGL::Irradiance gStadiumIrradiance;
extern EAGL::TAR SphereMap;

inline cRenderManager* cRenderManager::Get()
{
    return gRenderManager;
}

// The view port of the texture that is being drawn, or of the screen.
inline EAGL::ViewPort* GetCurrentViewPort()
{
    EAGL::TextureRenderContext* context = EAGL::Device::Get()->GetCurrentTextureRenderContext();
    return context ? context->GetCurrentViewPort()
                   : EAGL::Device::Get()->GetCurrentRenderContext()->GetCurrentViewPort();
}

#endif

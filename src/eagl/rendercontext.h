// rendercontext.h: EAGL's render targets: the screen (libeaglSNz.a(rendercontext.o,
// rendercontext_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps) and render-to-texture
// (texturerc.o, texturerc_cmn.o). The file name is ours. Layouts are EA's, from the DWARF in the
// disc's libmatd.a (InstanceCrowd.o .debug offsets; all 25 objects agree), except the texture
// classes, which that DWARF does not define. It does not record which scope the override and fog
// enums are declared in; EAGL, beside the class that holds them, is a guess. Left out: the
// inline members whose bodies it does not record (GetObjectType, GetFrameRate,
// GetCurrentFrameNumber, and every operator new and delete overload but the RenderContext pair
// its matched callers use).
#ifndef EAGL_RENDERCONTEXT_H
#define EAGL_RENDERCONTEXT_H

#include "eagl/base.h"
#include "eagl/renderclear.h"
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/os/OSMessage.h>

namespace EAGL {

class ViewPort;
class RenderContextBase;
class RenderContext;
class TextureRenderContext;
class Device;
class GCBuffer;
class TAR;

// 0x67EA.
enum FilterModeOverride {
    FMO_POINT = 1,
    FMO_BILINEAR = 2,
    FMO_ANISOTROPIC = 3,
    FMO_NOOVERRIDE = -1,
};

// 0x685D.
enum AlphaWritesOverride {
    AWO_ALPHAWRITESDISABLED = 1,
    AWO_ALPHAWRITESENABLED = 2,
    AWO_NOOVERRIDE = -1,
};

// 0x68D5.
enum MipMapModeOverride {
    MMMO_OFF = 0,
    MMMO_NEAREST = 1,
    MMMO_LINEAR = 2,
    MMMO_NOOVERRIDE = -1,
};

// 0x6944.
enum AnisotropyOverride {
    AO_ANISO_1 = 0,
    AO_ANISO_2 = 1,
    AO_ANISO_4 = 2,
};

// GX's fog curves under EAGL's names (0x699E).
enum FogTableMode {
    FTM_NONE = 0,
    FTM_EXP = 4,
    FTM_EXP2 = 5,
    FTM_REVEXP = 6,
    FTM_REVEXP2 = 7,
    FTM_LINEAR = 2,
};

// A render target's fog and the game-wide render-state overrides (0x6101).
class RenderContextExtensionBase {
public:
    bool mFogEnable;                 // 0x00
    float mFogStartZ;                // 0x04
    float mFogEndZ;                  // 0x08
    FogTableMode mFogType;           // 0x0C
    Colour mFogColour;               // 0x10
    bool mFogRangeAdjust;            // 0x14
    RenderContextBase* mpBaseObject; // 0x18

    static VerbosityControl sVerbosityControl;
    static bool gEnableDestinationAlpha;
    static bool gVisibilityTestStarted;
    static float gOverrideMipmapLODBias;
    static FilterModeOverride gOverrideFilterMode;
    static AlphaWritesOverride gOverrideAlphaWrites;
    static bool gConstDestAlphaEnable;
    static unsigned char gConstDestAlphaValue;
    static MipMapModeOverride gOverrideMipMapMode;
    static AnisotropyOverride gOverrideMaxAniso;
    static const int DEFAULT_BASE_VERBOSITY;

    RenderContextExtensionBase(RenderContextBase* baseObject);
    virtual ~RenderContextExtensionBase(); // vtable pointer at 0x1C

    void SetFogEnable(bool enable);
    void SetFogTableMode(FogTableMode mode);
    void SetFogStartZ(float startZ);
    void SetFogEndZ(float endZ);
    void SetFogColour(const Colour& colour);
    void SetFogRangeAdjust(bool enable);
    void EnactFogSettings() const;

    static bool GetOverrideMipmapLODBias(float& bias);
    static bool GetOverrideFilterMode(FilterModeOverride& mode);
    static bool GetOverrideAlphaWrites(AlphaWritesOverride& mode);
    static bool GetOverrideMipMapMode(MipMapModeOverride& mode);
    static void GetOverrideMaxAniso(AnisotropyOverride& maxAniso);
};

// The screen's extension: its gamma and the volatile command buffers (0x60D6).
class RenderContextExtension : public RenderContextExtensionBase {
public:
    RenderContext* mpBaseObject; // 0x20
    GXGamma mGamma;              // 0x24

    static VerbosityControl sVerbosityControl;
    static unsigned char gDoScreenClear;
    static bool gIsDebugTokenEnabled;
    static GCBuffer* gVolatileBuffers[2];
    static unsigned int gVolatileBufferSize;
    static int gCurrentVolatileBuffer;
    static bool gDataStuffing;
    static const int DEFAULT_BASE_VERBOSITY;

    RenderContextExtension(RenderContext* baseObject);
    virtual ~RenderContextExtension();

    static void WaitForDrawsToComplete();
    static void SetVolatileBufferSize(unsigned int size);
    static unsigned int GetVolatileBufferHighWaterMark();
    static void ResetVolatileBufferHighWaterMark();
    static GCBuffer* GetCurrentVolatileBuffer();
    static void StartDataStuffing(void* dest, unsigned int numbytes);
    static void StuffData(const void* data, unsigned int size);
    static void StopDataStuffing();
    void GetFrameBuffer(void*& buffer, GXRenderModeObj*& renderMode) const;
    void SetFifoSize(unsigned int size);
    void SetRenderMode(GXRenderModeObj* mode, unsigned short overscanY);
    static bool IsDebugTokenEnabled();
    static void SendDebugToken();
    void SetEFBCopy(int left, int top, int width, int height, int textureWidth,
                    int textureHeight, GXTexFmt format, unsigned char mipmap);
    void GetEFBAsTAR(TAR* texture, bool clear, bool sync, bool sharpFilter);
};

// In progress: the DWARF does not define this class. Its constructor (0x803E081C) builds the base
// and then fills the bytes after it.
class TextureRenderContextExtension : public RenderContextExtensionBase {
public:
    TextureRenderContext* mpBaseObject; // 0x20
    bool mOverridePixelFormat;         // 0x24
    int mPixelFormat;                   // 0x28

    static VerbosityControl sVerbosityControl EAGL_DATA;
    static const int DEFAULT_BASE_VERBOSITY;

    TextureRenderContextExtension(TextureRenderContext* baseObject);
    virtual ~TextureRenderContextExtension();
    int GetPixelFormat() const;
};

} // namespace EAGL

// The namespace of DerivedContextType is not recorded; EAGLInternal, beside
// RenderContextPrivateBase that uses it, is a guess.
namespace EAGLInternal {

// Which kind of render target a RenderContextBase is (0x6E07).
enum DerivedContextType {
    RCT_RENDERCONTEXT = 0,
    RCT_TEXTURERENDERCONTEXT = 1,
};

// The state every render target keeps: its viewports and its place in the device's list (0x6E67).
class RenderContextPrivateBase {
public:
    EAGL::RenderContextBase* mNextRC;      // 0x00
    EAGL::RenderContextBase* mpBaseObject; // 0x04
    EAGL::ViewPort* mpCurrentViewPort;     // 0x08
    EAGL::ViewPort* mFirstViewPort;        // 0x0C

    RenderContextPrivateBase(EAGL::RenderContextBase* baseObject);
    virtual ~RenderContextPrivateBase(); // vtable pointer at 0x10

    void SetCurrentViewPort(EAGL::ViewPort* viewPort);
};

// The screen's state: video mode, frame buffers, GPU FIFO, motion blur and GPU breakpoints
// (0x747E).
class RenderContextPrivate : public RenderContextPrivateBase {
public:
    typedef void (*GPBreakCallback)(unsigned int); // 0x84F2

    // A breakpoint in the GPU's command stream (0x7F80).
    struct GPBreak {
        volatile void* mBreakAddress; // 0x0
        unsigned int mToken;          // 0x4
        GPBreakCallback mCallback;    // 0x8

        static volatile bool gBreakSet;

        void ProcessGPBreak();
        bool ReleaseGPBreak(GPBreak& next);
        void SetGPBreak(unsigned int token, GPBreakCallback callback);
    };

    GXRenderModeObj* mRenderMode;    // 0x14
    EAGL::RenderContext* mpBaseObject; // 0x18
    float mScreenWidth;              // 0x1C
    float mScreenHeight;             // 0x20
    int mColourDepth;                // 0x24
    int mZBufferDepth;               // 0x28
    int mDesiredVIWidth;             // 0x2C
    int mDesiredVIHeight;            // 0x30
    int mDesiredVIXOrigin;           // 0x34
    int mDesiredVIYOrigin;           // 0x38
    unsigned int mFbSize;            // 0x3C
    GXRenderModeObj mRenderModeObj;  // 0x40
    void* mFifoBuffer;               // 0x7C
    void* mFrameBuffer;              // 0x80
    volatile int mFirstFrame;        // 0x84
    GXFifoObj* mFifoObj;             // 0x88
    unsigned int mFifoSize;          // 0x8C
    void* mLastWritePtr;             // 0x90
    EAGL::TAR* mBlurTexture;         // 0x94
    float mBlurAmount;               // 0x98
    bool mBlurOk;                    // 0x9C
    bool mBlurHalfSize;              // 0xA0
    bool mSyncOnVBL;                 // 0xA4
    bool mCullClockwise;             // 0xA8
    bool mZWritesEnable;             // 0xAC
    bool mDitherEnable;              // 0xB0

    static volatile unsigned int gWaitForGPULoops;
    static volatile unsigned int gFIFOFullLoops;
    static float gCyclesPerIdleLoop;
    static int gBeginEndNestLevel;
    static volatile bool gEndFrameProcessed;
    static volatile unsigned short gCurrentToken;
    static unsigned short gBreakToken;
    static int gBreakTokenCount;
    static volatile unsigned short gLastToken;
    static volatile unsigned int gFrameCycles;
    static volatile unsigned int gLastCycleCount;
    static unsigned int gCPUFrequency;
    static volatile bool gDrawsDone;
    static volatile bool gUseVSyncCallback;
    static bool gEnableDebugTrap;
    static int gVSyncCallbackRefCount;
    static OSMessageQueue gMessageQueue;
    static void* gMessages[]; // the DWARF's bound is not a constant
    static GXRenderModeObj* gRenderMode;
    static unsigned short gOverScanYAdjust;
    static bool gFrameBuffersInitialized;
    static volatile bool gWaitingForEndFrameToken;
    static volatile unsigned short gPixPassedZTest[4096];
    static volatile unsigned short gPixSubmitted[4096];
    static volatile char gVisibilityValid[4096];
    static GPBreak gGPBreaklist[128];
    static volatile int gGPBreakPointHead;
    static volatile int gGPBreakPointTail;

    RenderContextPrivate(EAGL::RenderContext* baseObject);
    virtual ~RenderContextPrivate();
    void SetRenderContextStates();
    void DrawMotionBlurPoly();

    static void BreakPtCallback(unsigned int);
    static void VSyncCallback(unsigned long);
    static void ProcessGPBreakPoint();
    static void SetGPBreakPoint(unsigned int token, GPBreakCallback callback);
    static void ReleaseGPBreakPoint();
    static void ReceiveToken(unsigned short token);
};

// In progress: the DWARF does not define this class.
class TextureRenderContextPrivate : public RenderContextPrivateBase {
public:
    EAGL::TextureRenderContext* mpBaseObject; // 0x14
    EAGL::TAR* mTexture;                      // 0x18
    unsigned int mUnknown1C;
    unsigned int mUnknown20;
    unsigned int mUnknown24;
    unsigned int mUnknown28;
    bool mCullClockwise;                      // 0x2C
    bool mZWritesEnable;                      // 0x30
    bool mDitherEnable;                       // 0x34

    TextureRenderContextPrivate(EAGL::TextureRenderContext* baseObject);
    virtual ~TextureRenderContextPrivate();

    float GetPhysicalXOffset() const;
};

} // namespace EAGLInternal

namespace EAGL {

// What every render target shares: its extension, its kind and its private state (0x6C66).
class RenderContextBase {
public:
    RenderContextExtensionBase& EXTENSION_OBJ;            // 0x00
    const EAGLInternal::DerivedContextType mObjectType;   // 0x04
    EAGLInternal::RenderContextPrivateBase& mPrivate;     // 0x08

    static VerbosityControl sVerbosityControl;
    static const int DEFAULT_BASE_VERBOSITY;

    // 0x803D9160 stores these three into the members in this order; the names are ours.
    RenderContextBase(EAGLInternal::DerivedContextType objectType,
                      RenderContextExtensionBase& extension,
                      EAGLInternal::RenderContextPrivateBase& privateState);

    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void GetSize(float& width, float& height) const = 0;
    virtual ~RenderContextBase(); // vtable pointer at 0x0C

    ViewPort* GetCurrentViewPort() const;
    ViewPort* NewViewPort();
    void DeleteViewPort(ViewPort* viewPort);
};

// The screen (0x701E).
class RenderContext : public RenderContextBase {
public:
    RenderContextExtension EXTENSION_OBJ;      // 0x10
    EAGLInternal::RenderContextPrivate mPrivate; // 0x38
    Device* mDevice;                           // 0xEC

    static VerbosityControl sVerbosityControl;
    static unsigned int gCurrentFrameNumber;
    static const int DEFAULT_BASE_VERBOSITY;

    // EAGL's allocator macro; the DWARF's __nw(size) and __dl(ptr, size).
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    RenderContext(Device* device);
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void GetSize(float& width, float& height) const;
    virtual ~RenderContext();
    void SetSize(float width, float height);
    int GetColourDepth() const;
    void SetSyncOnVBL(bool enable);
    bool SetZWritesEnable(bool enable);
    bool GetZWritesEnable(bool& enable) const;
};

// In progress: the DWARF does not define this class. Its constructor (0x803E09B4) places the
// extension at 0x10, the private state at 0x3C and the device at 0x74; its destructor frees 0x78
// bytes.
class TextureRenderContext : public RenderContextBase {
public:
    TextureRenderContextExtension EXTENSION_OBJ;        // 0x10
    EAGLInternal::TextureRenderContextPrivate mPrivate; // 0x3C
    Device* mDevice;                                    // 0x74

    static VerbosityControl sVerbosityControl;
    static const int DEFAULT_BASE_VERBOSITY;

    // EAGL's allocator macro, as on the classes the DWARF records.
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    TextureRenderContext(Device* device);
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void GetSize(float& width, float& height) const;
    virtual ~TextureRenderContext();
    bool SetZWritesEnable(bool enable);
    bool SetTexture(TAR* texture);
};

// Whether presenting the screen also clears the embedded frame buffer.
bool IsScreenClearEnabled();

} // namespace EAGL

namespace EAGLInternal {

// The pixel-format selection shared by screen and texture rendering.
extern "C" int lbl_80627324;

} // namespace EAGLInternal

#endif

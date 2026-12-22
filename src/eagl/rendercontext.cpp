// rendercontext.cpp: libeaglSNz.a(rendercontext.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The screen render target and its controls for copies, fog, and command buffers.
#include "eagl/rendercontext.h"
#include "eagl/device.h"
#include "eagl/gcbuffer.h"
#include "eagl/printmessage.h"
#include "eagl/profiler.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "eagl/tevstage.h"
#include "realcore/realmem.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPerf.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/os/OSInterrupt.h>
#include <dolphin/vi.h>

#include "eagl/viewport.h"

using namespace EAGL;
using namespace EAGLInternal;

// The display buffer's lines are whole 16-pixel blocks.
#define VI_PAD_WIDTH(width) ((unsigned short)(((unsigned short)(width) + 15) & ~15))

// Counters for the time the game waits on the GPU; nothing in the game uses them.
volatile unsigned int RenderContextPrivate::gWaitForGPULoops = 0;
volatile unsigned int RenderContextPrivate::gFIFOFullLoops = 0;
float RenderContextPrivate::gCyclesPerIdleLoop = 0.0f;
bool RenderContextPrivate::gEnableDebugTrap = false;

int RenderContextPrivate::gBeginEndNestLevel = 0;
volatile bool RenderContextPrivate::gEndFrameProcessed = true;

// Numbers the draw commands sent to the GPU; SendDebugToken stops at the chosen one.
volatile unsigned short RenderContextPrivate::gCurrentToken = 0x8000;
unsigned short RenderContextPrivate::gBreakToken = 0;
int RenderContextPrivate::gBreakTokenCount = 1;
volatile unsigned short RenderContextPrivate::gLastToken = 0;

volatile bool RenderContextPrivate::gDrawsDone = false;
volatile bool RenderContextPrivate::gUseVSyncCallback = false;
int RenderContextPrivate::gVSyncCallbackRefCount = 0;
volatile unsigned int RenderContextPrivate::gFrameCycles = 0xFFFFFFFF;
volatile unsigned int RenderContextPrivate::gLastCycleCount = 0;

GXRenderModeObj* RenderContextPrivate::gRenderMode = 0;
unsigned short RenderContextPrivate::gOverScanYAdjust = 0;
bool RenderContextPrivate::gFrameBuffersInitialized = false;
volatile bool RenderContextPrivate::gWaitingForEndFrameToken = false;

unsigned char RenderContextExtension::gDoScreenClear = GX_TRUE;
bool RenderContextExtension::gIsDebugTokenEnabled = false;
GCBuffer* RenderContextExtension::gVolatileBuffers[2] = {0, 0};
unsigned int RenderContextExtension::gVolatileBufferSize = 0x10000;
int RenderContextExtension::gCurrentVolatileBuffer = 0;
bool RenderContextExtension::gDataStuffing = false;

bool RenderContextExtensionBase::gEnableDestinationAlpha = false;
bool RenderContextExtensionBase::gVisibilityTestStarted = false;
float RenderContextExtensionBase::gOverrideMipmapLODBias = 0.0f;
FilterModeOverride RenderContextExtensionBase::gOverrideFilterMode = FMO_NOOVERRIDE;
AlphaWritesOverride RenderContextExtensionBase::gOverrideAlphaWrites = AWO_NOOVERRIDE;
bool RenderContextExtensionBase::gConstDestAlphaEnable = false;
unsigned char RenderContextExtensionBase::gConstDestAlphaValue = 0;
MipMapModeOverride RenderContextExtensionBase::gOverrideMipMapMode = MMMO_NOOVERRIDE;
AnisotropyOverride RenderContextExtensionBase::gOverrideMaxAniso = AO_ANISO_4;

// The queue of GPU breakpoints is a ring: added at the head, released from the tail.
volatile int RenderContextPrivate::gGPBreakPointHead = 0;
volatile int RenderContextPrivate::gGPBreakPointTail = 0;
volatile bool RenderContextPrivate::GPBreak::gBreakSet = false;

// Separate diagnostic levels for the target extension and its screen settings.
const int RenderContextExtensionBase::DEFAULT_BASE_VERBOSITY = 4;
const int RenderContextExtension::DEFAULT_BASE_VERBOSITY = 3;
VerbosityControl RenderContextExtensionBase::sVerbosityControl(DEFAULT_BASE_VERBOSITY);
VerbosityControl RenderContextExtension::sVerbosityControl(DEFAULT_BASE_VERBOSITY);

// The end of a frame waits here until the GPU has finished the one before.
OSMessageQueue RenderContextPrivate::gMessageQueue;
void* RenderContextPrivate::gMessages[1];
RenderContextPrivate::GPBreak RenderContextPrivate::gGPBreaklist[128];

// What the GPU counted at each visibility token.
volatile unsigned short RenderContextPrivate::gPixPassedZTest[4096];
volatile unsigned short RenderContextPrivate::gPixSubmitted[4096];
volatile char RenderContextPrivate::gVisibilityValid[4096];

// Shares an extension and private state between screen and texture targets.
RenderContextBase::RenderContextBase(DerivedContextType objectType,
                                     RenderContextExtensionBase& extension,
                                     RenderContextPrivateBase& privateState)
    : EXTENSION_OBJ(extension), mObjectType(objectType), mPrivate(privateState) {}

// Deletes the views still attached to the render target.
RenderContextBase::~RenderContextBase() {
    while (mPrivate.mFirstViewPort != 0)
        DeleteViewPort(mPrivate.mFirstViewPort);
}

// Releases the command FIFO and video buffers before the base removes the views.
RenderContext::~RenderContext() {
    if (GCBuffer* commands = RenderContextExtension::gVolatileBuffers[0]) {
        EAGLFree(commands->mbegin, commands->msize);
        commands->msize = 0;
        delete commands;
        RenderContextExtension::gVolatileBuffers[0] = 0;
    }
    if (GCBuffer* commands = RenderContextExtension::gVolatileBuffers[1]) {
        EAGLFree(commands->mbegin, commands->msize);
        commands->msize = 0;
        delete commands;
        RenderContextExtension::gVolatileBuffers[1] = 0;
    }
    if (mPrivate.mFrameBuffer) {
        EAGLFree(mPrivate.mFrameBuffer, mPrivate.mFbSize);
        mPrivate.mFrameBuffer = 0;
    }
    if (mPrivate.mFifoBuffer) {
        EAGLFree(mPrivate.mFifoBuffer, mPrivate.mFifoSize);
        mPrivate.mFifoBuffer = 0;
    }
    RenderContextPrivate::gFrameBuffersInitialized = false;
}

// Blend the previous frame across the screen before copying the next blur texture.
void RenderContextPrivate::DrawMotionBlurPoly() {
    // White, with the amount of blur as its alpha.
    unsigned int colour = (unsigned int)(mBlurAmount * 224.0f);
    if (!colour)
        return;
    colour |= 0xFFFFFF00;

    bool overBrightColour, overBrightAlpha;
    TevStage::GetPS2StyleOverBright(overBrightColour, overBrightAlpha);
    TevStage::SetPS2StyleOverBright(false, false);

    mBlurTexture->Use();
    TevStage stage;
    stage.Use(0);
    TevStage::SetNumActiveStages(1);
    TevStage::SetHardware();
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GeoPrimStateExtension::SetCurrentVertex(Coordinates | Colour0 | UV0, Direct);
    GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT5, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT5, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT5, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_F32, 0);
    GXSetCullMode(GX_CULL_NONE);

    Mtx44 projection;
    C_MTXOrtho(projection, 0.0f, mScreenHeight, 0.0f, mScreenWidth, 0.0f, -1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetCurrentMtx(GX_IDENTITY);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_COPY);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);

    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXColor1u32(colour);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(mScreenWidth, 0.0f, 0.0f);
    GXColor1u32(colour);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(mScreenWidth, mScreenHeight, 0.0f);
    GXColor1u32(colour);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(0.0f, mScreenHeight, 0.0f);
    GXColor1u32(colour);
    GXTexCoord2f32(0.0f, 1.0f);
    TevStage::SetPS2StyleOverBright(overBrightColour, overBrightAlpha);
    GeoPrimStateExtension::InvalidateGlobalCachedState();
}

// Capture the frame for motion blur and queue its display copy after the GPU finishes drawing.
void RenderContext::EndFrame() {
    Profiler::ProcessProfile();
    if (!mPrivate.mBlurTexture) {
        mPrivate.mBlurOk = false;
    } else if (mPrivate.mBlurAmount > 0.0f) {
        if (mPrivate.mBlurOk)
            mPrivate.DrawMotionBlurPoly();
        RenderContextExtension& extension = EXTENSION_OBJ;
        unsigned short textureWidth = mPrivate.mBlurTexture->GetShape()->width;
        unsigned short textureHeight = mPrivate.mBlurTexture->GetShape()->height;
        extension.SetEFBCopy(0, 0, (unsigned short)(int)mPrivate.mScreenWidth,
                             (unsigned short)(int)mPrivate.mScreenHeight,
                             textureWidth, textureHeight, GX_TF_RGB565,
                             mPrivate.mBlurHalfSize ? GX_TRUE : GX_FALSE);
        extension.GetEFBAsTAR(mPrivate.mBlurTexture, false, false, false);
        if (!mPrivate.mFirstFrame)
            mPrivate.mBlurOk = true;
    } else {
        mPrivate.mBlurOk = false;
    }

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    RenderContextPrivate::gUseVSyncCallback = mPrivate.mSyncOnVBL;
    void* message;
    OSReceiveMessage(&RenderContextPrivate::gMessageQueue, &message, 1);
    RenderContextPrivate::gEndFrameProcessed = false;
    RenderContextPrivate::gWaitingForEndFrameToken = true;
    GXSetDrawSync(0x8000);
    RenderContextPrivate::SetGPBreakPoint(0, RenderContextPrivate::BreakPtCallback);
    GXCopyDisp(mPrivate.mFrameBuffer, RenderContextExtension::gDoScreenClear);
    GXFlush();
    RenderContextExtension::gCurrentVolatileBuffer ^= 1;
    GCBuffer* buffer = RenderContextExtension::GetCurrentVolatileBuffer();
    int used = buffer->mcurpos - buffer->mbegin;
    if (used > buffer->mhighwater)
        buffer->mhighwater = used;
    buffer->mcurpos = buffer->mbegin;
    --RenderContextPrivate::gBeginEndNestLevel;
    ++gCurrentFrameNumber;
}

// Finish the frame immediately when vertical-blank synchronization is off.
void RenderContextPrivate::BreakPtCallback(unsigned int) {
    if (!gUseVSyncCallback) {
        gWaitingForEndFrameToken = false;
        Device* device = Device::Get();
        RenderContextPrivate& privateState = device->GetCurrentRenderContext()->mPrivate;
        if (!gEndFrameProcessed || !gUseVSyncCallback) {
            gDrawsDone = false;
            ReleaseGPBreakPoint();
            if (privateState.mFirstFrame) {
                --privateState.mFirstFrame;
                if (!privateState.mFirstFrame) {
                    VISetBlack(false);
                    VIFlush();
                }
            }
            unsigned int cycles = Profiler::GetCycle();
            gFrameCycles = cycles - gLastCycleCount;
            gLastCycleCount = cycles;
            gEndFrameProcessed = true;
            void* message;
            OSSendMessage(&gMessageQueue, &message, 0);
        }
    } else {
        gDrawsDone = true;
    }
}

// Starts the screen with its fog and private state; the frame buffers are set up later.
RenderContext::RenderContext(Device* device)
    : RenderContextBase(RCT_RENDERCONTEXT, EXTENSION_OBJ, mPrivate), EXTENSION_OBJ(this),
      mPrivate(this), mDevice(device) {}

// Applies the screen's culling, depth-write, and dither settings.
void RenderContextPrivate::SetRenderContextStates() {
    GeoPrimStateExtension::gCullClockwise = mCullClockwise;
    GeoPrimStateExtension::gZWritesEnable = mZWritesEnable;
    GeoPrimStateExtension::SetRenderContextStates();
    if (RenderContextExtensionBase::gEnableDestinationAlpha) {
        GXSetDither(mDitherEnable ? GX_TRUE : GX_FALSE);
    }
}

// Makes the screen current before drawing the frame's views.
void RenderContext::BeginFrame() {
    RenderContextPrivate& privateState = mPrivate;
    ++RenderContextPrivate::gBeginEndNestLevel;
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    Device::Get()->mPrivate.SetCurrentRenderContext(this);
    GeoPrimStateExtension::gCullClockwise = privateState.mCullClockwise;
    GeoPrimStateExtension::gZWritesEnable = privateState.mZWritesEnable;
    GeoPrimStateExtension::SetRenderContextStates();
    if (RenderContextExtensionBase::gEnableDestinationAlpha) {
        GXSetDither(privateState.mDitherEnable ? GX_TRUE : GX_FALSE);
    }
    ViewPortExtension::gpFirstViewPort = 0;
}

// Release a completed frame on retrace when presentation waits for vertical blank.
void RenderContextPrivate::VSyncCallback(unsigned long) {
    if (!gDrawsDone)
        return;

    Device* device = Device::Get();
    RenderContextPrivate& privateState = device->GetCurrentRenderContext()->mPrivate;
    if (gEndFrameProcessed && gUseVSyncCallback)
        return;

    gDrawsDone = false;
    ReleaseGPBreakPoint();
    if (privateState.mFirstFrame) {
        --privateState.mFirstFrame;
        if (!privateState.mFirstFrame) {
            VISetBlack(false);
            VIFlush();
        }
    }
    unsigned int cycles = Profiler::GetCycle();
    gFrameCycles = cycles - gLastCycleCount;
    gLastCycleCount = cycles;
    gEndFrameProcessed = true;
    void* message;
    OSSendMessage(&gMessageQueue, &message, 0);
}

// Records visibility results when the GPU reaches a measurement token.
void RenderContextPrivate::ReceiveToken(unsigned short token) {
    if (token == 0x8000) {
        gWaitingForEndFrameToken = false;
    } else {
        gLastToken = token;
        if ((token & 0xF000) == 0x4000) {
            u32 topIn, topOut, bottomIn, bottomOut, cleared, copyClocks;
            unsigned int index = token & 0xFFF;
            GXReadPixMetric(&topIn, &topOut, &bottomIn, &bottomOut, &cleared, &copyClocks);
            gPixPassedZTest[index] = bottomOut + topOut;
            gPixSubmitted[index] = bottomIn + topIn;
            gVisibilityValid[index] = 1;
            ReleaseGPBreakPoint();
        }
    }
}

// Numbers a draw command on the GPU; stops in the debugger when the chosen token is reached.
void RenderContextExtension::SendDebugToken() {
    if (RenderContextPrivate::gCurrentToken == 0xDFFF)
        RenderContextPrivate::gCurrentToken = 0x8000;
    ++RenderContextPrivate::gCurrentToken;
    GXSetDrawSync(RenderContextPrivate::gCurrentToken);
    if (RenderContextPrivate::gCurrentToken == RenderContextPrivate::gBreakToken) {
        --RenderContextPrivate::gBreakTokenCount;
        if (RenderContextPrivate::gBreakTokenCount <= 0) {
            PrintMessage(0, "EAGL::RenderContextExtension::SendDebugToken -- Your token "
                            "breakpoint has been reached.\n");
            asm(".long 1");
        }
    }
}

// Dispatches the callback for the oldest pending GPU breakpoint.
void RenderContextPrivate::ProcessGPBreakPoint() {
    gGPBreaklist[gGPBreakPointTail].ProcessGPBreak();
}

// Appends a breakpoint at the GPU FIFO's current write position.
void RenderContextPrivate::SetGPBreakPoint(unsigned int token, GPBreakCallback callback) {
    gGPBreaklist[gGPBreakPointHead].SetGPBreak(token, callback);
    ++gGPBreakPointHead;
    if (gGPBreakPointHead >= 128)
        gGPBreakPointHead = 0;
}

// Advances the tail only when the oldest slot is released.
void RenderContextPrivate::ReleaseGPBreakPoint() {
    int next = gGPBreakPointTail + 1;
    if (next >= 128)
        next = 0;
    if (gGPBreaklist[gGPBreakPointTail].ReleaseGPBreak(gGPBreaklist[next]))
        gGPBreakPointTail = next;
}

// Passes the caller's token through from the queue to the callback.
void RenderContextPrivate::GPBreak::ProcessGPBreak() {
    mCallback(mToken);
}

// Frees this slot and keeps the FIFO armed only if another breakpoint is pending.
bool RenderContextPrivate::GPBreak::ReleaseGPBreak(GPBreak& next) {
    if (!mBreakAddress)
        return false;
    if (next.mBreakAddress) {
        GXEnableBreakPt((void*)next.mBreakAddress);
        gBreakSet = true;
    } else {
        GXDisableBreakPt();
        gBreakSet = false;
    }
    mBreakAddress = 0;
    return true;
}

// Publishes a breakpoint only after its token and callback are ready.
void RenderContextPrivate::GPBreak::SetGPBreak(unsigned int token, GPBreakCallback callback) {
    GXFlush();
    void* read;
    void* write;
    GXGetFifoPtrs(GXGetCPUFifo(), &read, &write);
    while (mBreakAddress) {
    }
    mToken = token;
    mCallback = callback;
    BOOL interrupts = OSDisableInterrupts();
    mBreakAddress = write;
    if (!gBreakSet) {
        gBreakSet = true;
        GXEnableBreakPt(write);
    }
    OSRestoreInterrupts(interrupts);
}

// Changes the dimensions reported to the views on this screen.
void RenderContext::SetSize(float width, float height) {
    mPrivate.mScreenWidth = width;
    mPrivate.mScreenHeight = height;
}

// The screen's dimensions in pixels.
void RenderContext::GetSize(float& width, float& height) const {
    width = mPrivate.mScreenWidth;
    height = mPrivate.mScreenHeight;
}

// The screen's colour depth in bits.
int RenderContext::GetColourDepth() const {
    return mPrivate.mColourDepth;
}

// Chooses whether to synchronize this screen with vertical blanking.
void RenderContext::SetSyncToVBL(bool enable) {
    mPrivate.mSyncOnVBL = enable;
    RenderContextPrivate::gUseVSyncCallback = enable;
}

// Applies depth writes to the screen context and the active draw state.
bool RenderContext::SetZWritesEnable(bool enable) {
    mPrivate.mZWritesEnable = enable;
    GeoPrimStateExtension::gZWritesEnable = enable;
    GeoPrimStateExtension::SetRenderContextStates();
    return true;
}

// Returns the screen's depth-write setting.
bool RenderContext::GetZWritesEnable(bool& enable) const {
    enable = mPrivate.mZWritesEnable;
    return true;
}

// Waits for pending GX draws and advances the frame number used to retire data.
void RenderContextExtension::WaitForDrawsToComplete() {
    GXDrawDone();
    RenderContext::gCurrentFrameNumber += 5;
}

// The active buffer of the pair that alternates each frame.
GCBuffer* RenderContextExtension::GetCurrentVolatileBuffer() {
    return gVolatileBuffers[gCurrentVolatileBuffer];
}

// Invalidates stale CPU cache lines before routing GX writes into the buffer.
void RenderContextExtension::StartDataStuffing(void* dest, unsigned int numbytes) {
    DCInvalidateRange(dest, numbytes);
    if (gDataStuffing)
        StopDataStuffing();
    gDataStuffing = true;
    GXRedirectWriteGatherPipe(dest);
}

// Copies command bytes into the GPU write-gather pipe.
void RenderContextExtension::StuffData(const void* data, unsigned int size) {
    const unsigned char* source = (const unsigned char*)data;
    while (size >= 32) {
        const double* words = (const double*)source;
        double first = words[0];
        double second = words[1];
        double third = words[2];
        double fourth = words[3];
        GXWGFifo.f64 = first;
        GXWGFifo.f64 = second;
        GXWGFifo.f64 = third;
        GXWGFifo.f64 = fourth;
        source += 32;
        size -= 32;
    }
    while (size >= 8) {
        GXWGFifo.f64 = *(const double*)source;
        source += 8;
        size -= 8;
    }
    while (size) {
        GXWGFifo.u8 = *source++;
        --size;
    }
}

// Restores GX writes to the FIFO.
void RenderContextExtension::StopDataStuffing() {
    GXRestoreWriteGatherPipe();
    gDataStuffing = false;
}

// Picks the TV mode, allocates the display buffer and starts GX with its command FIFO.
int RenderContext::SetupFrameBuffers() {
    unsigned short overscanY = 0;
    if (!RenderContextPrivate::gRenderMode) {
        switch (VIGetTvFormat()) {
        case VI_NTSC:
            PrintMessage(0, "VI_NTSC\n");
            mPrivate.mRenderMode = &GXNtsc480IntDf;
            overscanY = 16;
            break;
        case VI_PAL:
            PrintMessage(0, "VI_PAL\n");
            mPrivate.mRenderMode = &GXPal528IntDf;
            break;
        case VI_MPAL:
            PrintMessage(0, "VI_MPAL\n");
            mPrivate.mRenderMode = &GXMpal480IntDf;
            overscanY = 16;
            break;
        default:
            OSPanic("rendercontext.cpp", 1146, "Invalid TV format\n");
            break;
        }
    } else {
        mPrivate.mRenderModeObj = *RenderContextPrivate::gRenderMode;
        mPrivate.mRenderMode = RenderContextPrivate::gRenderMode;
        overscanY = RenderContextPrivate::gOverScanYAdjust;
    }
    GXAdjustForOverscan(mPrivate.mRenderMode, &mPrivate.mRenderModeObj, 0, overscanY);
    mPrivate.mRenderMode = &mPrivate.mRenderModeObj;
    VISetBlack(true);
    mPrivate.mFirstFrame = 1;

    unsigned short width = (unsigned short)mPrivate.mScreenWidth;
    unsigned short height = (unsigned short)mPrivate.mScreenHeight;
    if (mPrivate.mDesiredVIWidth != -1)
        mPrivate.mRenderMode->viWidth = mPrivate.mDesiredVIWidth;
    if (mPrivate.mDesiredVIHeight != -1)
        mPrivate.mRenderMode->viHeight = mPrivate.mRenderMode->xfbHeight = mPrivate.mDesiredVIHeight;
    if (mPrivate.mDesiredVIXOrigin != -1)
        mPrivate.mRenderMode->viXOrigin = mPrivate.mDesiredVIXOrigin;
    if (mPrivate.mDesiredVIYOrigin != -1)
        mPrivate.mRenderMode->viYOrigin = mPrivate.mDesiredVIYOrigin;

    if (width > mPrivate.mRenderMode->viWidth)
        OSPanic("rendercontext.cpp", 1196,
                "Error : Width of frame buffer set by RenderContext::SetSize() must not exceed the "
                "width of the VI.\n");
    mPrivate.mRenderMode->fbWidth = width;
    if (height > mPrivate.mRenderMode->xfbHeight)
        OSPanic("rendercontext.cpp", 1206,
                "Error : Height of frame buffer set by RenderContest::SetSize() must be less than "
                "the external frame buffer height.\n");
    if (height < 128)
        OSPanic("rendercontext.cpp", 1213,
                "Error : The height of the frame buffer must be a minimum of 128 pixels\n");
    if (height & 1)
        OSPanic("rendercontext.cpp", 1219,
                "Error : The height of the frame buffer must a multiple of 2 (i.e. an even "
                "number)\n");
    mPrivate.mRenderMode->efbHeight = height;

    unsigned int size =
        VI_PAD_WIDTH(mPrivate.mRenderMode->fbWidth) * mPrivate.mRenderMode->xfbHeight * 2;
    if (mPrivate.mFrameBuffer && size > mPrivate.mFbSize) {
        EAGLFree(mPrivate.mFrameBuffer, mPrivate.mFbSize);
        mPrivate.mFrameBuffer = 0;
    }
    if (!mPrivate.mFrameBuffer) {
        mPrivate.mFrameBuffer = EAGLMalloc(size, "FrameBuffer");
        MEM_fill(mPrivate.mFrameBuffer, 0x10801080, size);
        DCStoreRange(mPrivate.mFrameBuffer, size);
        mPrivate.mFbSize = size;
    }
    VIConfigure(mPrivate.mRenderMode);

    if (!RenderContextPrivate::gFrameBuffersInitialized) {
        mPrivate.mFifoBuffer = EAGLMalloc(mPrivate.mFifoSize, "FIFO");
        DCInvalidateRange(mPrivate.mFifoBuffer, mPrivate.mFifoSize);
        mPrivate.mFifoObj = GXInit(mPrivate.mFifoBuffer, mPrivate.mFifoSize);
        GXSetMisc(GX_MT_XF_FLUSH, 8);
        GXSetDispCopyGamma(EXTENSION_OBJ.mGamma);

        PrintMessage(0, "Using a double buffered volatile buffer of size %i each\n",
                     RenderContextExtension::gVolatileBufferSize);
        if (!RenderContextExtension::gVolatileBuffers[0]) {
            RenderContextExtension::gVolatileBuffers[0] = new GCBuffer("Volatile buffer overflow.");
            if (!RenderContextExtension::gVolatileBuffers[0]->SetSize(
                    RenderContextExtension::gVolatileBufferSize)) {
                PrintMessage(0,
                             "RenderContext::SetupFrameBuffers() - Could not allocate a GCBuffer "
                             "of size %d for volatile data\n",
                             RenderContextExtension::gVolatileBufferSize);
                OSPanic("rendercontext.cpp", 1286, "");
            }
            RenderContextExtension::gVolatileBuffers[1] = new GCBuffer("Volatile buffer overflow.");
            if (!RenderContextExtension::gVolatileBuffers[1]->SetSize(
                    RenderContextExtension::gVolatileBufferSize)) {
                PrintMessage(0,
                             "RenderContext::SetupFrameBuffers() - Could not allocate a second "
                             "GCBuffer of size %d for volatile data\n",
                             RenderContextExtension::gVolatileBufferSize);
                OSPanic("rendercontext.cpp", 1295, "");
            }
        }
        GCBuffer* buffer = RenderContextExtension::GetCurrentVolatileBuffer();
        int used = buffer->mcurpos - buffer->mbegin;
        if (used > buffer->mhighwater)
            buffer->mhighwater = used;
        buffer->mcurpos = buffer->mbegin;

        GXColor black = {0, 0, 0, 0};
        GXSetCopyClear(black, 0xFFFFFF);
        VISetPostRetraceCallback(RenderContextPrivate::VSyncCallback);
        GXSetDrawSyncCallback(RenderContextPrivate::ReceiveToken);
        GXSetBreakPtCallback(RenderContextPrivate::ProcessGPBreakPoint);
        if (RenderContextPrivate::gVSyncCallbackRefCount == 0) {
            void* message;
            OSInitMessageQueue(&RenderContextPrivate::gMessageQueue,
                               RenderContextPrivate::gMessages, 1);
            OSSendMessage(&RenderContextPrivate::gMessageQueue, &message, 0);
        }
        ++RenderContextPrivate::gVSyncCallbackRefCount;
    }

    GXSetViewport(0.0f, 0.0f, mPrivate.mRenderMode->fbWidth, mPrivate.mRenderMode->xfbHeight, 0.0f,
                  1.0f);
    GXSetScissor(0, 0, mPrivate.mRenderMode->fbWidth, mPrivate.mRenderMode->efbHeight);
    GXSetDispCopySrc(0, 0, VI_PAD_WIDTH(mPrivate.mRenderMode->fbWidth),
                     mPrivate.mRenderMode->efbHeight);
    GXSetDispCopyDst(VI_PAD_WIDTH(mPrivate.mRenderMode->fbWidth), mPrivate.mRenderMode->xfbHeight);
    GXSetDispCopyYScale(
        GXGetYScaleFactor(mPrivate.mRenderMode->efbHeight, mPrivate.mRenderMode->xfbHeight));
    GXSetCopyFilter(mPrivate.mRenderMode->aa, mPrivate.mRenderMode->sample_pattern, GX_TRUE,
                    mPrivate.mRenderMode->vfilter);
    if (mPrivate.mRenderMode->aa) {
        GXSetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
        mPrivate.mZBufferDepth = mPrivate.mColourDepth = 16;
    } else {
        if (RenderContextExtensionBase::gEnableDestinationAlpha) {
            GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
            GXSetDither(mPrivate.mDitherEnable ? GX_TRUE : GX_FALSE);
        } else {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }
        mPrivate.mZBufferDepth = mPrivate.mColourDepth = 24;
    }
    GXCopyDisp(mPrivate.mFrameBuffer, GX_TRUE);
    VISetNextFrameBuffer(mPrivate.mFrameBuffer);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    RenderContextPrivate::gFrameBuffersInitialized = true;
    return -1;
}

// Starts a render target's list of views empty.
RenderContextPrivateBase::RenderContextPrivateBase(RenderContextBase* baseObject)
    : mNextRC(0), mpBaseObject(baseObject), mpCurrentViewPort(0), mFirstViewPort(0) {}

// Disposes of the base private state.
RenderContextPrivateBase::~RenderContextPrivateBase() {}

// Starts a 640x448 screen with a 256K command FIFO, no motion blur and depth writes on.
RenderContextPrivate::RenderContextPrivate(RenderContext* baseObject)
    : RenderContextPrivateBase(baseObject), mRenderMode(0), mpBaseObject(baseObject),
      mScreenWidth(640.0f), mScreenHeight(448.0f), mColourDepth(24), mZBufferDepth(24),
      mDesiredVIWidth(-1), mDesiredVIHeight(-1), mDesiredVIXOrigin(-1), mDesiredVIYOrigin(-1),
      mFbSize(0), mFrameBuffer(0), mFifoObj(0), mFifoSize(0x40000), mLastWritePtr(0),
      mBlurTexture(0), mBlurAmount(0.0f), mBlurOk(false), mBlurHalfSize(true), mSyncOnVBL(true),
      mCullClockwise(false), mZWritesEnable(true), mDitherEnable(true) {}

// Stops the retrace callback with the last screen and frees the motion blur texture.
RenderContextPrivate::~RenderContextPrivate() {
    if (gVSyncCallbackRefCount != 0) {
        --gVSyncCallbackRefCount;
        VISetPostRetraceCallback(0);
    }
    if (mBlurTexture) {
        MEM_free((SHAPE*)mBlurTexture->GetShape());
        delete mBlurTexture;
    }
}

// Starts a target without fog, with range adjustment ready if it is enabled.
RenderContextExtensionBase::RenderContextExtensionBase(RenderContextBase* baseObject)
    : mFogEnable(false), mFogStartZ(0.0f), mFogEndZ(0.0f), mFogType(FTM_NONE),
      mFogColour(0), mFogRangeAdjust(true), mpBaseObject(baseObject) {}

// Disposes of the target's extension state.
RenderContextExtensionBase::~RenderContextExtensionBase() {}

// Starts the screen's extension with normal gamma.
RenderContextExtension::RenderContextExtension(RenderContext* baseObject)
    : RenderContextExtensionBase(baseObject), mpBaseObject(baseObject), mGamma(GX_GM_1_0) {}

// Disposes of the screen's extension.
RenderContextExtension::~RenderContextExtension() {}

// Turns fog on or off for the active view.
void RenderContextExtensionBase::SetFogEnable(bool enable) {
    mFogEnable = enable;
    EnactFogSettings();
}

// Chooses the fog curve for the active view.
void RenderContextExtensionBase::SetFogTableMode(FogTableMode mode) {
    mFogType = mode;
    EnactFogSettings();
}

// Moves the start of the fog toward or away from the camera.
void RenderContextExtensionBase::SetFogStart(float startZ) {
    mFogStartZ = startZ;
    EnactFogSettings();
}

// Sets the far distance used by the fog curve.
void RenderContextExtensionBase::SetFogEnd(float endZ) {
    mFogEndZ = endZ;
    EnactFogSettings();
}

// Sets the active view's fog colour.
void RenderContextExtensionBase::SetFogColour(Colour colour) {
    mFogColour = colour;
    EnactFogSettings();
}

// Sets whether the active view corrects fog for position across the screen.
void RenderContextExtensionBase::SetFogRangeAdjustEnable(bool enable) {
    mFogRangeAdjust = enable;
    EnactFogSettings();
}

// Applies fog with the current view's projection once the target has an active view.
void RenderContextExtensionBase::EnactFogSettings() const {
    ViewPort* viewPort = mpBaseObject->GetCurrentViewPort();
    if (viewPort != 0)
        viewPort->mPrivate.EnactFogSettings();
}

// The global bias used to override a texture's mipmap level selection.
bool RenderContextExtensionBase::GetMipmapLODBiasOverride(float& bias) {
    bias = gOverrideMipmapLODBias;
    return true;
}

// The global texture filter override.
bool RenderContextExtensionBase::GetFilterModeOverride(FilterModeOverride& mode) {
    mode = gOverrideFilterMode;
    return true;
}

// The global alpha-write override.
bool RenderContextExtensionBase::GetAlphaWritesOverride(AlphaWritesOverride& mode) {
    mode = gOverrideAlphaWrites;
    return true;
}

// The global mipmap filter override.
bool RenderContextExtensionBase::GetMipMapModeOverride(MipMapModeOverride& mode) {
    mode = gOverrideMipMapMode;
    return true;
}

// The global upper limit on texture anisotropy.
void RenderContextExtensionBase::GetMaxAnisotropyOverride(AnisotropyOverride& maxAniso) {
    maxAniso = gOverrideMaxAniso;
}

// Sets the preferred video mode and vertical overscan adjustment.
void RenderContextExtension::SetRenderMode(GXRenderModeObj& mode, unsigned short overscanY) {
    RenderContextPrivate::gRenderMode = &mode;
    RenderContextPrivate::gOverScanYAdjust = overscanY;
}

// Ignored in this build of the library: the debug tokens stay as they are.
void RenderContextExtension::SetDebugTokenEnable(bool) {}

// Whether the renderer inserts GPU debug tokens.
bool RenderContextExtension::GetDebugTokenEnable() {
    return gIsDebugTokenEnabled;
}

// Gives a copy operation both the screen buffer and its video mode.
void RenderContextExtension::GetXFBInformation(void*& buffer, GXRenderModeObj*& renderMode) const {
    buffer = mpBaseObject->mPrivate.mFrameBuffer;
    renderMode = mpBaseObject->mPrivate.mRenderMode;
}

// Controls whether the display copy clears the embedded frame buffer.
void RenderContextExtension::SetScreenClearOptimization(bool enable) {
    gDoScreenClear = enable ? GX_TRUE : GX_FALSE;
}

// Whether presenting this screen also clears the embedded frame buffer.
bool RenderContextExtension::GetScreenClearOptimization() {
    return gDoScreenClear == GX_TRUE;
}

// Sets the command buffer capacity before the frame buffers are initialized.
void RenderContextExtension::SetFifoSize(unsigned int size) {
    if (!RenderContextPrivate::gFrameBuffersInitialized)
        mpBaseObject->mPrivate.mFifoSize = size;
}

// Describes the embedded frame buffer rectangle and the destination texture for a GX copy.
void RenderContextExtension::SetEFBCopy(int left, int top, int width, int height, int textureWidth,
                                        int textureHeight, GXTexFmt format, unsigned char mipmap) {
    GXSetTexCopySrc(left, top, width, height);
    GXSetTexCopyDst(textureWidth, textureHeight, format, mipmap);
}

// Copies the embedded framebuffer into a texture and restores the video filter.
void RenderContextExtension::GetEFBAsTAR(TAR* texture, bool clear, bool sync, bool sharpFilter) {
    GXRenderModeObj* renderMode = mpBaseObject->mPrivate.mRenderMode;
    if (sharpFilter) {
        const unsigned char filter[7] = {9, 9, 9, 10, 9, 9, 9};
        GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_TRUE, filter);
    } else {
        GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_FALSE, renderMode->vfilter);
    }
    const SHAPE* shape = texture->GetShape();
    const unsigned char* payload;
    if (shape->referenced) {
        payload = (const unsigned char*)shape + *(const unsigned int*)(shape + 1);
    } else {
        payload = (const unsigned char*)(shape + 1);
    }
    GXCopyTex((void*)payload, clear);
    GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_TRUE, renderMode->vfilter);
    if (sync) {
        GXPixModeSync();
    }
}

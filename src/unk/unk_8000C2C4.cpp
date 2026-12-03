#include "unk/platformruntime.h"

#include "eagl/base.h"

typedef struct _GXRenderModeObj GXRenderModeObj;

// Components supplied as words to the diagnostic framebuffer operations.
struct FrameBufferColor {
    unsigned int mY;
    unsigned int mCb;
    unsigned int mCr;
};

// Diagnostic framebuffer state, including the borrowed image and mode.
struct PlatformFrameBuffer {
    void* mImage;
    GXRenderModeObj* mMode;
    unsigned int mImageSize;
    short mColumn;
    short mRow;
    FrameBufferColor mTextColor;
    int mMirrorLog;
};

extern PlatformFrameBuffer* lbl_80615850;

extern "C" PlatformFrameBuffer* fn_8000C2C4(PlatformFrameBuffer* buffer, void* image, GXRenderModeObj* mode);

// Diagnostic text can also go to the platform message log.
extern "C" void SetVideoFrameBufferLogMirroring(PlatformFrameBuffer* buffer, int enabled)
{
    buffer->mMirrorLog = enabled;
}

// The diagnostic writer uses signed text column and row coordinates.
extern "C" void SetVideoFrameBufferTextPosition(PlatformFrameBuffer* buffer, short column, short row)
{
    buffer->mColumn = column;
    buffer->mRow = row;
}

// Keep the first luma byte of each pixel pair while replacing the other three components.
extern "C" void FillVideoFrameBufferColor(PlatformFrameBuffer* buffer, const FrameBufferColor* color)
{
    for (unsigned int* pixelPair = static_cast<unsigned int*>(buffer->mImage);
         pixelPair < reinterpret_cast<unsigned int*>(static_cast<char*>(buffer->mImage) + buffer->mImageSize);
         ++pixelPair) {
        *pixelPair = (*pixelPair & 0xFF000000) | ((color->mCb << 16) | (color->mY << 8) | color->mCr);
    }
}

// Set the color used for subsequent diagnostic text.
extern "C" void SetVideoFrameBufferTextColor(PlatformFrameBuffer* buffer, const FrameBufferColor* color)
{
    buffer->mTextColor.mY = color->mY;
    buffer->mTextColor.mCb = color->mCb;
    buffer->mTextColor.mCr = color->mCr;
}

// Schedules the framebuffer address and flushes the VI configuration.
extern "C" void PresentVideoFrameBuffer(const PlatformFrameBuffer* buffer)
{
    VISetNextFrameBuffer(buffer->mImage);
    VIFlush();
}

// Install one diagnostic record around the image and mode supplied by the caller.
extern "C" void InstallActiveVideoFrameBuffer(void* image, GXRenderModeObj* mode)
{
    if (!lbl_80615850) {
        PlatformFrameBuffer* buffer = static_cast<PlatformFrameBuffer*>(
            EAGLInternal::EAGLMalloc(sizeof(PlatformFrameBuffer), 0));
        lbl_80615850 = fn_8000C2C4(buffer, image, mode);
    }
}

// Ignore log configuration until a diagnostic framebuffer is available.
extern "C" void SetActiveVideoFrameBufferLogMirroring(int enabled)
{
    if (lbl_80615850)
        SetVideoFrameBufferLogMirroring(lbl_80615850, enabled);
}

// Ignore the color fill until a diagnostic framebuffer is available.
extern "C" void FillActiveVideoFrameBufferColor(const FrameBufferColor* color)
{
    if (lbl_80615850)
        FillVideoFrameBufferColor(lbl_80615850, color);
}

// Ignore text color changes until a diagnostic framebuffer is available.
extern "C" void SetActiveVideoFrameBufferTextColor(const FrameBufferColor* color)
{
    if (lbl_80615850)
        SetVideoFrameBufferTextColor(lbl_80615850, color);
}

// The active buffer is optional until the framebuffer record is installed.
extern "C" void PresentActiveVideoFrameBuffer()
{
    if (lbl_80615850)
        PresentVideoFrameBuffer(lbl_80615850);
}

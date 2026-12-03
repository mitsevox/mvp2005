#include "unk/platformruntime.h"

// Only the first word of the existing display record is used to present a buffer.
struct PlatformFrameBuffer {
    void* mImage;
};

extern PlatformFrameBuffer* lbl_80615850;

// Schedules the framebuffer address and flushes the VI configuration.
extern "C" void PresentVideoFrameBuffer(const PlatformFrameBuffer* buffer)
{
    VISetNextFrameBuffer(buffer->mImage);
    VIFlush();
}

// The active buffer is optional until the framebuffer record is installed.
extern "C" void PresentActiveVideoFrameBuffer()
{
    if (lbl_80615850)
        PresentVideoFrameBuffer(lbl_80615850);
}

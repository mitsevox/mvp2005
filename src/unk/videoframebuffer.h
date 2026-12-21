// videoframebuffer.h: the diagnostic text screen, which draws letters straight into the picture
// the TV is showing. The crash handler prints its report on it. The code is in unk_8000C2C4.cpp.
#ifndef UNK_VIDEO_FRAME_BUFFER_H
#define UNK_VIDEO_FRAME_BUFFER_H

typedef struct _GXRenderModeObj GXRenderModeObj;

// Components supplied as words to the diagnostic framebuffer operations.
struct FrameBufferColor {
    unsigned int mY;
    unsigned int mCb;
    unsigned int mCr;
};

extern "C" {
void InstallActiveVideoFrameBuffer(void* image, GXRenderModeObj* mode);
void SetActiveVideoFrameBufferLogMirroring(int enabled);
void FillActiveVideoFrameBufferColor(const FrameBufferColor* color);
void SetActiveVideoFrameBufferTextColor(const FrameBufferColor* color);
void PresentActiveVideoFrameBuffer();
}

#endif

// videoframebuffer.h: the diagnostic text screen, which draws letters straight into the picture
// the TV is showing. The crash handler prints its report on it. The code is in textscreen.cpp.
#ifndef UNK_VIDEO_FRAME_BUFFER_H
#define UNK_VIDEO_FRAME_BUFFER_H

#include "eagl/base.h"

typedef struct _GXRenderModeObj GXRenderModeObj;

// Components supplied as words to the diagnostic framebuffer operations.
struct FrameBufferColor {
    unsigned int mY;
    unsigned int mCb;
    unsigned int mCr;
};

// The colors of the screen, close to those of a TV's test bars. The game only uses white letters on blue.
extern const FrameBufferColor gTextScreenWhite EAGL_DATA;
extern const FrameBufferColor gTextScreenYellow EAGL_DATA;
extern const FrameBufferColor gTextScreenCyan EAGL_DATA;
extern const FrameBufferColor gTextScreenGreen EAGL_DATA;
extern const FrameBufferColor gTextScreenMagenta EAGL_DATA;
extern const FrameBufferColor gTextScreenRed EAGL_DATA;
extern const FrameBufferColor gTextScreenBlue EAGL_DATA;
extern const FrameBufferColor gTextScreenBlack EAGL_DATA;

extern "C" {
void InstallActiveVideoFrameBuffer(void* image, GXRenderModeObj* mode);
void SetActiveVideoFrameBufferLogMirroring(int enabled);
void FillActiveVideoFrameBufferColor(const FrameBufferColor* color);
void SetActiveVideoFrameBufferTextColor(const FrameBufferColor* color);
void PresentActiveVideoFrameBuffer();
}

#endif

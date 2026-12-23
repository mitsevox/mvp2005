// The diagnostic text screen: letters drawn straight into the picture that the TV shows, for the crash
// report and for the disc functions' warnings.
#include "unk/platformruntime.h"
#include "unk/videoframebuffer.h"

#include "dolphin/gx/GXFrameBuffer.h"
#include "dolphin/os/OSCache.h"
#include "eagl/base.h"
#include "eagl/printmessage.h"
#include <stdarg.h>
#include <stdio.h>

// The longest line of text, with its end.
enum { MAX_TEXT_LENGTH = 1024 };

// A picture that text is drawn into. It borrows the picture and its mode. The class name is EA's,
// from the name that its object is allocated under.
class DBGVIOCtrl {
public:
    DBGVIOCtrl(void* image, GXRenderModeObj* mode);
    // EAGL's memory takes no name, so the one given here goes nowhere.
    void* operator new(size_t size, const char* name) { return EAGLInternal::EAGLMalloc(size, 0); }
    void SetLogMirroring(int enabled);
    void SetTextPosition(short column, short row);
    void DrawText(const char* text);
    void Fill(const FrameBufferColor* color);
    void SetTextColor(const FrameBufferColor* color);
    void Present() const;

private:
    void* mImage;
    GXRenderModeObj* mMode;
    unsigned int mImageSize;
    short mColumn;
    short mRow;
    FrameBufferColor mTextColor;
    int mMirrorLog;
};

// The one text screen, once it is installed.
DBGVIOCtrl* gTextScreen = 0;

// The screen's colors.
const FrameBufferColor gTextScreenWhite = { 180, 100, 100 };
const FrameBufferColor gTextScreenYellow = { 162, 44, 142 };
const FrameBufferColor gTextScreenCyan = { 131, 156, 44 };
const FrameBufferColor gTextScreenGreen = { 112, 72, 58 };
const FrameBufferColor gTextScreenMagenta = { 84, 184, 198 };
const FrameBufferColor gTextScreenRed = { 65, 100, 212 };
const FrameBufferColor gTextScreenBlue = { 0, 180, 114 };
const FrameBufferColor gTextScreenBlack = { 16, 128, 128 };

// The letters from the space on: 8 rows for each, with 4 bits for a dot.
unsigned char gTextScreenFont[] __attribute__((aligned(8))) = {
#include "gc/textscreenfont.inc"
};

extern "C" int vsnprintf(char* text, size_t size, const char* format, va_list arguments);

// Draws text into a picture (the code is at the end of the file). A pixel takes half of the color, so it
// holds only Y and Cb.
extern "C" void DrawTextInPicture(int column, int row, int width, void* image, const char* text, unsigned short color);

// Sets a screen up on a picture, with white letters from its top left corner.
DBGVIOCtrl::DBGVIOCtrl(void* image, GXRenderModeObj* mode)
{
    mImage = image;
    mMode = &GXNtsc480Int;
    mColumn = 0;
    mRow = 0;
    mMirrorLog = 0;
    if (mode)
        mMode = mode;
    mImageSize = ((mMode->fbWidth + 15) & 0xFFF0) * mMode->xfbHeight * 2;
    mTextColor.mY = gTextScreenWhite.mY;
    mTextColor.mCb = gTextScreenWhite.mCb;
    mTextColor.mCr = gTextScreenWhite.mCr;
}

// Diagnostic text can also go to the platform message log.
void DBGVIOCtrl::SetLogMirroring(int enabled)
{
    mMirrorLog = enabled;
}

// The diagnostic writer uses signed text column and row coordinates.
void DBGVIOCtrl::SetTextPosition(short column, short row)
{
    mColumn = column;
    mRow = row;
}

// Draws a line of text at the position, and prints it to the log too when that is on.
void DBGVIOCtrl::DrawText(const char* text)
{
    if (text) {
        DrawTextInPicture(mColumn, mRow, mMode->fbWidth, mImage, text, (mTextColor.mY << 8) + mTextColor.mCb);
        DCFlushRange(mImage, mImageSize);
        if (mMirrorLog) {
            char line[MAX_TEXT_LENGTH];
            sprintf(line, "%.*s\n", MAX_TEXT_LENGTH - 2, text);
            line[MAX_TEXT_LENGTH - 2] = '\n';
            line[MAX_TEXT_LENGTH - 1] = 0;
            EAGL::PrintMessage(0, line);
        }
    }
}

// Keep the first luma byte of each pixel pair while replacing the other three components.
void DBGVIOCtrl::Fill(const FrameBufferColor* color)
{
    for (unsigned int* pixelPair = static_cast<unsigned int*>(mImage);
         pixelPair < reinterpret_cast<unsigned int*>(static_cast<char*>(mImage) + mImageSize);
         ++pixelPair) {
        *pixelPair = (*pixelPair & 0xFF000000) | ((color->mCb << 16) | (color->mY << 8) | color->mCr);
    }
}

// Set the color used for subsequent diagnostic text.
void DBGVIOCtrl::SetTextColor(const FrameBufferColor* color)
{
    mTextColor.mY = color->mY;
    mTextColor.mCb = color->mCb;
    mTextColor.mCr = color->mCr;
}

// Schedules the framebuffer address and flushes the VI configuration.
void DBGVIOCtrl::Present() const
{
    VISetNextFrameBuffer(mImage);
    VIFlush();
}

// Install one diagnostic record around the image and mode supplied by the caller.
extern "C" void InstallActiveVideoFrameBuffer(void* image, GXRenderModeObj* mode)
{
    if (!gTextScreen)
        gTextScreen = new ("DBGVIOCtrl (SI)") DBGVIOCtrl(image, mode);
}

// Ignore log configuration until a diagnostic framebuffer is available.
extern "C" void SetActiveVideoFrameBufferLogMirroring(int enabled)
{
    if (gTextScreen)
        gTextScreen->SetLogMirroring(enabled);
}

// Ignore the color fill until a diagnostic framebuffer is available.
extern "C" void FillActiveVideoFrameBufferColor(const FrameBufferColor* color)
{
    if (gTextScreen)
        gTextScreen->Fill(color);
}

// Ignore text color changes until a diagnostic framebuffer is available.
extern "C" void SetActiveVideoFrameBufferTextColor(const FrameBufferColor* color)
{
    if (gTextScreen)
        gTextScreen->SetTextColor(color);
}

// The active buffer is optional until the framebuffer record is installed.
extern "C" void PresentActiveVideoFrameBuffer()
{
    if (gTextScreen)
        gTextScreen->Present();
}

// Prints text on the screen, cut to one line. Nothing happens before there is a screen.
extern "C" void PrintActiveVideoFrameBufferList(short column, short row, const char* format, va_list arguments)
{
    char text[MAX_TEXT_LENGTH];
    int length;
    if (arguments) {
        length = vsnprintf(text, sizeof(text), format, arguments);
    } else {
        sprintf(text, "%.*s", MAX_TEXT_LENGTH - 2, format);
        length = -1;
    }
    if (length == -1)
        text[MAX_TEXT_LENGTH - 1] = 0;
    if (gTextScreen) {
        gTextScreen->SetTextPosition(column, row);
        gTextScreen->DrawText(text);
    }
}

// The same with the arguments in the call.
extern "C" void PrintActiveVideoFrameBuffer(short column, short row, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    PrintActiveVideoFrameBufferList(column, row, format, arguments);
    va_end(arguments);
}

// DrawTextInPicture. A letter is 8 rows of 8 four-bit groups in the font, a word for each row, and a group
// whose top bit is set is drawn as a block 2 pixels wide and 2 lines high. The picture's lines are taken to
// be 640 pixels long, whatever the width is.
asm(
    ".text\n"
    ".align 2\n"
    ".globl DrawTextInPicture\n"
    ".type DrawTextInPicture,@function\n"
    "DrawTextInPicture:\n"
    "mflr 0\n"
    "stw 0,4(1)\n"
    "stwu 1,-16(1)\n"
    "stw 14,8(1)\n"
    "stw 15,12(1)\n"
    "lis 9,gTextScreenFont@ha\n"  // the font
    "addi 9,9,gTextScreenFont@l\n"
    "subi 7,7,1\n"
    "slwi 3,3,5\n"
    "slwi 4,4,5\n"
    "mullw 5,4,5\n"
    "add 5,3,5\n"
    "add 5,5,6\n"  // where the first letter starts
    "mr 4,8\n"
    "slwi 15,4,16\n"
    "or 15,4,15\n"  // two pixels of the color
    ".LTextInPictureLetter:\n"
    "lbzu 10,1(7)\n"
    "mr 4,9\n"
    "cmpwi 10,0\n"
    "beq .LTextInPictureEnd\n"
    "subi 10,10,32\n"  // the font starts at the space
    "li 14,8\n"
    "slwi 10,10,5\n"
    "add 6,10,4\n"
    "li 12,1\n"
    "subi 6,6,4\n"
    ".LTextInPictureRow:\n"
    "lwzu 11,4(6)\n"
    "cmpwi 11,0\n"
    "li 10,8\n"
    "bge .LTextInPicture1\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture1:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture2\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture2:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture3\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture3:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture4\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture4:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture5\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture5:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture6\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture6:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture7\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture7:\n"
    "slwi. 11,11,4\n"
    "addi 5,5,4\n"
    "bge .LTextInPicture8\n"
    "stw 15,0(5)\n"
    "stw 15,1280(5)\n"
    ".LTextInPicture8:\n"
    "subf. 14,12,14\n"
    "addi 5,5,4\n"
    "addi 5,5,2528\n"  // two lines down
    "bne .LTextInPictureRow\n"
    "subi 5,5,20448\n"  // the top of the next letter
    "b .LTextInPictureLetter\n"
    ".LTextInPictureEnd:\n"
    "lwz 0,20(1)\n"
    "mtlr 0\n"
    "lwz 14,8(1)\n"
    "lwz 15,12(1)\n"
    "addi 1,1,16\n"
    "blr\n"
    ".size DrawTextInPicture,.-DrawTextInPicture\n"
);

// The object goes on with a file that reads the game's headers. The linker dropped all the code of that file.
#include "common/main/tp.h"
#include "common/ai/general/basedirections.h"

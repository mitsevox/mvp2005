// debugtext.cpp: the text a programmer can put on the screen while the game runs (debugtext.h).
// Built inside render_all.cpp; the file name is ours.
#include "common/render/debugtext.h"
#include "common/render/beastscalability.h"
#include "common/assetmanager/assetmanager.h"
#include "common/render/native_render_api.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// Nothing uses it.
int gUnusedDebugTextWord = 0;

// The one list of lines drawn over the game, what is left out where the machine is slow, and the one list of
// lines of text.
cDebugLines* gDebugLines;
cLevelOfDetail* gGameLevelOfDetail;
cDebugText* gDebugTextList;

// The one list of lines drawn over the game.
cDebugLines* GetDebugLines()
{
    return gDebugLines;
}

// The one list of lines of text.
cDebugText* GetDebugText()
{
    return gDebugTextList;
}

// Adds a line if there is room. A line longer than 50 characters is cut.
void cDebugText::Add(float seconds, float x, float y, const char* text, int white)
{
    if (mCount >= 64)
        return;
    strncpy(mLines[mCount].mText, text, 50);
    mLines[mCount].mText[50] = 0;
    mLines[mCount].mX = x;
    mLines[mCount].mY = y;
    mLines[mCount].mFrames = MAX((int)(seconds * 60.0f), 1);
    mLines[mCount].mWhite = white;
    ++mCount;
}

// Shows a line for one frame.
void PrintDebugText(float x, float y, const char* format, ...)
{
    if (gDrawDebugText) {
        char text[256];
        va_list args;
        va_start(args, format);
        vsprintf(text, format, args);
        va_end(args);
        GetDebugText()->Add(0.0f, x, y, text, 1);
    }
}

// Shows a line for some seconds.
void ShowDebugText(float seconds, float x, float y, const char* format, ...)
{
    if (gDrawDebugText) {
        char text[256];
        va_list args;
        va_start(args, format);
        vsprintf(text, format, args);
        va_end(args);
        GetDebugText()->Add(seconds, x, y, text, 1);
    }
}

// Draws the lines over the finished picture, on the dark box while the numbers of a swing are shown.
// They are not written to the depth buffer.
void cDebugText::Update()
{
    if (gDrawDebugText) {
        cRenderManager* renderManager = gRenderManager;
        if (gDisplaySwingCalcs)
            renderManager->DrawSwingNumbersBox();
        renderManager->DisableDepthWrites();
        for (int i = 0; i < mCount; ++i)
            renderManager->DrawText(mLines[i].mX, mLines[i].mY, mLines[i].mText, mLines[i].mWhite,
                                    cAssetManager::kReservedFont);
        renderManager->EnableDepthWrites();
    }
}

// Draws a line now, over what is already on the screen.
void DrawDebugText(float x, float y, const char* format, ...)
{
    if (gDrawDebugText) {
        char text[256];
        va_list args;
        va_start(args, format);
        vsprintf(text, format, args);
        va_end(args);
        cRenderManager* renderManager = gRenderManager;
        renderManager->DisableDepthWrites();
        renderManager->DrawText(x, y, text, 1, cAssetManager::kReservedFont);
        renderManager->EnableDepthWrites();
    }
}

// Removes the lines whose time is up and counts the others down. The last line takes the place of
// the one removed: each later line is copied there in turn.
void cDebugText::ClientSlot5()
{
    if (!gDrawDebugText) {
        Clear();
        return;
    }
    int i;
    for (i = 0; i < mCount;) {
        if (mLines[i].mFrames <= 0) {
            for (int j = i; j < mCount; ++j)
                mLines[i] = mLines[j];
            --mCount;
        } else {
            ++i;
        }
    }
    for (i = 0; i < mCount; ++i) {
        if (mLines[i].mFrames > 0)
            --mLines[i].mFrames;
    }
}

// Forgets every line.
void cDebugText::Clear()
{
    mCount = 0;
}

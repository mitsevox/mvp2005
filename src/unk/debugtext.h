// debugtext.h: the text and the lines a programmer can put on the screen while the game runs. Names
// are ours (evidence.tsv).
#ifndef DEBUGTEXT_H
#define DEBUGTEXT_H

#include "common/animation/animactor.h"

// Lines of text that stay on the screen for a while.
class cDebugText : public cAnimClient {
public:
    cDebugText() : cAnimClient(11, 0) { Clear(); }
    virtual ~cDebugText() {}

    // Drops the lines whose time is up.
    virtual void ClientSlot5();
    // Draws every line.
    virtual void Update();

    // Puts a line on the screen for some seconds, or for one frame if that is less.
    void Add(const char* text, float seconds, float x, float y, int unk);
    void Clear();

private:
    struct Line {
        char mText[52];
        float mX; // 0x34 position as fractions of the screen
        float mY;
        int mFrames; // 0x3C how much longer it is shown
        int mUnk40;
    };

    Line mLines[64];
    int mCount; // 0x1124
};

// Lines to draw over the game. This build draws none.
class cDebugLines : public cAnimClient {
public:
    cDebugLines() : cAnimClient(0) {}
    virtual ~cDebugLines() {}

    virtual void ClientSlot5() {}
    virtual void Update() {}
    virtual void Clear() {}
};

extern cDebugText* lbl_8068F1FC;
extern cDebugLines* lbl_8068F1F4;

// Whether debug text is shown.
extern int lbl_8068B4BC;

cDebugText* GetDebugText();
cDebugLines* GetDebugLines();

// Formats a line and shows it for one frame, or draws it at once.
void PrintDebugText(float x, float y, const char* format, ...);
void DrawDebugText(float x, float y, const char* format, ...);

#endif

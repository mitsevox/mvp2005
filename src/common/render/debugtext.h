// debugtext.h: the text and the lines a programmer can put on the screen while the game runs. Names
// are ours (evidence.tsv).
#ifndef DEBUGTEXT_H
#define DEBUGTEXT_H

#include "common/animation/animactor.h"

class cSceneBase;

// Lines of text that stay on the screen for a while.
class cDebugText : public cAnimClient {
public:
    cDebugText() : cAnimClient(11, 0) { Clear(); }
    virtual ~cDebugText() {}

    // Drops the lines whose time is up.
    virtual void ClientSlot5();
    // Draws every line.
    virtual void Update();

    // Puts a line on the screen for some seconds, or for one frame if that is less, white or tan.
    void Add(float seconds, float x, float y, const char* text, int white);
    void Clear();

private:
    struct Line {
        char mText[52];
        float mX; // 0x34 position as fractions of the screen
        float mY;
        int mFrames; // 0x3C how much longer it is shown
        int mWhite; // 0x40
    };

    Line mLines[64];
    int mCount; // 0x1124
};

class cLevelOfDetail;

// Lines to draw over the game. This build draws none.
class cDebugLines : public cAnimClient {
public:
    cDebugLines() : cAnimClient(0) {}
    virtual ~cDebugLines() {}

    virtual void ClientSlot5() {}
    virtual void Update() {}
    // Called for a scene before it is moved on by a tick. There are no lines to forget here.
    virtual void Clear(cSceneBase* scene) {}
    // Called for a scene after its layer is drawn.
    virtual void Draw(cSceneBase* scene) {}
};

// The one list of lines drawn over the game, what is left out where the machine is slow, and the one list of
// lines of text.
extern cDebugLines* gDebugLines;
extern cLevelOfDetail* gGameLevelOfDetail;
extern cDebugText* gDebugTextList;

// Whether debug text is shown.
extern bool gDrawDebugText;

cDebugText* GetDebugText();
cDebugLines* GetDebugLines();

// Whether the numbers of each swing are shown.
extern bool gDisplaySwingCalcs;

// Format a line and show it for one frame, show it for some seconds, or draw it at once.
void PrintDebugText(float x, float y, const char* format, ...);
void ShowDebugText(float seconds, float x, float y, const char* format, ...);
void DrawDebugText(float x, float y, const char* format, ...);

#endif

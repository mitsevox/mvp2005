// unwrittenscreens.h: screens whose code is not written yet. The screen factory
// (fescreenfactory.cpp) makes them all the same, so each stands here with its constructor and its
// size and nothing else. A screen leaves this file for its own when its code is written.
#ifndef UNWRITTENSCREENS_H
#define UNWRITTENSCREENS_H

#include "common/frontend/fescreen.h"
#include "common/frontend/screens/fesavebase.h"

// INGAMEROSTER.
class cFEIngameRoster : public cFEMenuScreen {
public:
    cFEIngameRoster(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

private:
    char mPad134[0x114]; // Not read yet.
};

// START.
class cFEStart : public cFESaveBase {
public:
    cFEStart(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

private:
    char mPad1D8[0x428]; // Not read yet.
};

// BACKGROUND.
class cFEBackground : public cFEMenuScreen {
public:
    cFEBackground(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
};

// TITLE.
class cFETitle : public cFESaveBase {
public:
    cFETitle(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

private:
    char mPad1D8[0x2C]; // Not read yet.
};

#endif

// fedemomovie.h: DEMOMOVIE, one of the menu screens. The factory (0x800BCF98) builds cFEDemoMovie
// for that name.
#ifndef FEDEMOMOVIE_H
#define FEDEMOMOVIE_H

#include "common/frontend/fescreen.h"

// Plays the demo film.
class cFEDemoMovie : public cFEMenuScreen {
public:
    cFEDemoMovie(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEDemoMovie() {}

    virtual bool CheckPointer(cFEScreen* screen);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);

    void EndDemo();
    static void MoveDone();

private:
    int mUnk134;
};

#endif

// fetsswitcher.h: TSSWITCHER, which picks the screen that celebrates. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FETSSWITCHER_H
#define FETSSWITCHER_H

#include "common/frontend/fescreen.h"

// Shows nothing. It picks the screen that comes after a game: the next day of the season, or one
// of the screens for a win in the playoffs.
class cFETSSwitcher : public cFEMenuScreen {
public:
    cFETSSwitcher(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFETSSwitcher() {}

    virtual void Init();
    virtual void OnEnter();

private:
    enum { FIRST_MOVIE = 57 }; // among the names of the movie player (femovieplayer.cpp)

    int FindMovie();
    void GetScreenName(char* name, int movie);
};

#endif

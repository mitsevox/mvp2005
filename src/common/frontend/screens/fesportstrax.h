// fesportstrax.h: SPORTSTRAX, one of the menu screens. The factory (0x800BCF98) builds
// cFESportstrax for that name.
#ifndef FESPORTSTRAX_H
#define FESPORTSTRAX_H

#include "common/frontend/fescreen.h"
#include "gamelib/corelib/libnode.h"

// The names of the songs, as text ids.
static const int sSongNames[] = {14181, 14184, 14187, 14190, 14193, 14196, 14199,
                                 14202, 14205, 14208, 14211, 14214, 14217};

// The banner that names the band, the song and the album when a song starts in the menus. The
// player can push it to another place, and skip to the next song while it is up.
class cFESportstrax : public cFEMenuScreen, public cLibNodeUser {
public:
    cFESportstrax(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFESportstrax() { sInstance = 0; }

    virtual void Init();
    virtual void Update();
    virtual bool CheckPointer(cFEScreen* screen);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool Unk1F0(int pad);
    virtual void GetNextScreen(char* name);
    virtual void OnEvent(int event, cGameEvent* payload, int value);

    static cFESportstrax* GetInstance();

private:
    static cFESportstrax* sInstance;

    static int sIsFirst;

    void Finish();
    bool IsShowing();
    static int CanSkip();
    void SetSong(int song);
    void Unk801431A4();

    cFEGroup* mAll;   // 0x140
    int mHomeX;       // 0x144 where the layout has the banner
    int mHomeY;       // 0x148
    int mUnk14C;      // 0x14C set to 0 only
    int mUnk150;      // 0x150 the same
    int mSongChanged; // 0x154
    int mUnk158;      // 0x158 the same as mUnk14C
};

#endif

// fesportstrax.h: SPORTSTRAX, one of the menu screens. The factory (0x800BCF98) builds
// cFESportstrax for that name.
#ifndef FESPORTSTRAX_H
#define FESPORTSTRAX_H

#include "common/frontend/fescreen.h"
#include "gamelib/corelib/libnode.h"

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

    // What is left to show of a song. The banner can be built again meanwhile.
    struct cSongState {
        int mSong;      // 0x00 its id: the ids of gSongIds (audio.h) count from 1
        int mIsNew;     // 0x04 it has just started
        int mIsOver;    // 0x08 the banner has been up long enough
        int mUnkC;      // 0x0C unused
        int mShowFrame; // 0x10 the frame of the front end from which the banner is up
        int mHideFrame; // 0x14 and until which
        int mCanSkip;   // 0x18
    };
    static cSongState sSong;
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

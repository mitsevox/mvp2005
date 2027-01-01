// felayout.h: cFELayout, the screens that are up together: one layout file from the disc, read by
// the screen factory. The class name follows EA's file kind (.fel, "layout big file"); the path and
// the other names are ours (evidence.tsv).
#ifndef FELAYOUT_H
#define FELAYOUT_H

#include "common/frontend/fescreen.h"

class cFELayout {
public:
    // The functions of a screen that a layout calls on its screens.
    typedef void (cFEScreen::*ScreenFunction)();
    typedef cFEScreen::ButtonFunction ButtonFunction;

    cFELayout(const char* name);
    virtual ~cFELayout();

    virtual void AddScreen(cFEScreen* screen);
    // Goes from the last screen to the first and stops at the first enabled one that used the
    // button.
    virtual void CallUntilUsed(int pad, ButtonFunction function);
    virtual void CallAll(ScreenFunction function);
    virtual void CallAllScreens(ScreenFunction function);

    // Calls each screen's own Init, once after the file is read.
    void InitScreens() { CallAll(&cFEScreen::Init); }
    void Draw() { CallAll(&cFEScreen::Draw); }
    // Before and after a frame's work.
    void BeginFrame() { CallAll(&cFEScreen::OnBeginFrame); }
    void EndFrame() { CallAll(&cFEScreen::OnEndFrame); }

    // The buttons. pad is the controller that pressed or let go of one.
    void OnAccept(int pad) { CallUntilUsed(pad, &cFEScreen::OnAccept); }
    void OnBack(int pad) { CallUntilUsed(pad, &cFEScreen::OnBack); }
    void OnButton2(int pad) { CallUntilUsed(pad, &cFEScreen::OnButton2); }
    void OnButton3(int pad) { CallUntilUsed(pad, &cFEScreen::OnButton3); }
    void OnButton4(int pad) { CallUntilUsed(pad, &cFEScreen::OnButton4); }
    void OnUp(int pad) { CallUntilUsed(pad, &cFEScreen::OnUp); }
    void OnUpReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnUpReleased); }
    void OnDown(int pad) { CallUntilUsed(pad, &cFEScreen::OnDown); }
    void OnDownReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnDownReleased); }
    void OnLeft(int pad) { CallUntilUsed(pad, &cFEScreen::OnLeft); }
    void OnLeftReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnLeftReleased); }
    void OnRight(int pad) { CallUntilUsed(pad, &cFEScreen::OnRight); }
    void OnRightReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnRightReleased); }
    void OnPrevious(int pad) { CallUntilUsed(pad, &cFEScreen::OnPrevious); }
    void OnPreviousReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnPreviousReleased); }
    void OnNext(int pad) { CallUntilUsed(pad, &cFEScreen::OnNext); }
    void OnNextReleased(int pad) { CallUntilUsed(pad, &cFEScreen::OnNextReleased); }
    void OnPrevious2(int pad) { CallUntilUsed(pad, &cFEScreen::OnPrevious2); }
    void OnPrevious2Released(int pad) { CallUntilUsed(pad, &cFEScreen::OnPrevious2Released); }
    void OnNext2(int pad) { CallUntilUsed(pad, &cFEScreen::OnNext2); }
    void OnNext2Released(int pad) { CallUntilUsed(pad, &cFEScreen::OnNext2Released); }
    void OnR3(int pad) { CallUntilUsed(pad, &cFEScreen::OnR3); }
    void OnR3Released(int pad) { CallUntilUsed(pad, &cFEScreen::OnR3Released); }
    void OnL3Released(int pad) { CallUntilUsed(pad, &cFEScreen::OnL3Released); }
    void OnZ(int pad) { CallUntilUsed(pad, &cFEScreen::OnZ); }
    void OnAutoAdvance(int pad) { CallUntilUsed(pad, &cFEScreen::OnAutoAdvance); }

    // The screen with this name; 0 when the layout has none.
    cFEScreen* FindScreen(const char* name);
    cFEScreen* GetScreen(const char* name);
    // The screens, in the order they were added.
    int GetNumScreens() const { return mNumScreens; }
    cFEScreen* GetScreenAt(int index) const { return mScreens[index]; }
    // Runs each screen's own update.
    void Update();
    // The screens come up, and go away.
    void OnEnter();
    void OnExit();
    void SetWidth(int width) { mWidth = width; }
    void SetHeight(int height) { mHeight = height; }
    // The first element with this name on any of the screens.
    cFEElement* FindElement(const char* name);

protected:
    int mWidth;
    int mHeight;
    char mName[44];
    cFEScreen* mScreens[100]; // 0x034
    int mNumScreens;          // 0x1C4
};

#endif

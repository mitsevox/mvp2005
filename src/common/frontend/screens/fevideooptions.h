// fevideooptions.h: VIDEOOPTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFEVideoOptions for that name.
#ifndef FEVIDEOOPTIONS_H
#define FEVIDEOOPTIONS_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPopup;

// The options for the picture. Most of the code is empty: the list looks like the ones of the sound
// options and the jukebox, but nothing is set here.
class cFEVideoOptions : public cFEMenuScreen, public cFECardAccess {
public:
    cFEVideoOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEVideoOptions();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

    void OnOptionsChanged();
    void OnChoiceChanged();
    void DiscardChanges();
    static void OnDiscardAnswer(int choice, cFEMenuScreen* owner);
    // The question of OnBack has to be answered.
    static bool MayNotLeave() { return false; }

private:
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    int mChoice;     // 0x188 of the first row
    int mLastChoice; // 0x18C the one before it was turned
    int mChoiceCount; // 0x190 nothing sets it
    int mUnk194;
    int mIsChanged; // 0x198 there is something to lose; nothing sets it
};

#endif

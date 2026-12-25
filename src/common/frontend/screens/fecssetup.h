// fecssetup.h: CSSETUP, one of the menu screens. The factory (0x800BCF98) builds cFECsSetup for
// that name.
#ifndef FECSSETUP_H
#define FECSSETUP_H

#include "common/database/ownerstadium.h"
#include "common/frontend/fescreen.h"

class cFENavBar;
class cStadiumOptions;
class cOwnerStadium;
class cFEGridGroup;
class cFEShape;
class cFEText;
class cFETextButton;
class cFETextList;
class cFETKeyboard;

// One part of the stadium: the options for it, and the spin group and list that show them.
struct sStadiumPart {
    void Clear() {
        mOptions = 0;
        mSpin = 0;
        mList = 0;
    }

    cStadiumOptions* mOptions;
    cFESpinGroup* mSpin;
    cFETextList* mList;
};

// The set-up of the user's own stadium: its name, a picture of it and what it is built from.
class cFECsSetup : public cFEMenuScreen {
public:
    cFECsSetup(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFECsSetup() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    static void OnNameEntered(const unsigned short* name);
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);

    void FillList(cStadiumOptions* options, cFETextList* list);
    void ShowRename(bool show);

    // Shows the picture and the title of a part of the stadium as it is picked now. The name of the
    // stadium can be typed only while the first one in the list of names is picked.
    void ShowSelectedPart(int part);
    // Takes the name that the user gave the stadium.
    void SetName(const unsigned short* name);

private:
    enum { COMMAND_LEAVE, COMMAND_BACK, COMMAND_ACCEPT, COMMAND_RENAME };

    cFEShape* mPicture;
    cFEText* mTitle;
    cFETextButton* mRename;
    cFEGridGroup* mSetup;
    cOwnerStadium* mCollection;
    cFENavBar* mNavBar;
    cFETKeyboard* mKeyboard;
    int mChanged; // since the screen came up
    sStadiumPart mParts[kNumStadiumParts];
};

#endif

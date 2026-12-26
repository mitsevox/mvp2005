// feuserprofedit.h: USERPROFEDIT, one of the menu screens. The factory (0x800BCF98) builds
// cFEUserProfEdit for that name.
#ifndef FEUSERPROFEDIT_H
#define FEUSERPROFEDIT_H

#include "common/frontend/fescreen.h"

class cFEPopup;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETKeyboard;
class cFETextButton;
class cFETextList;

// Changes a user profile: its name, its league and its team.
class cFEUserProfEdit : public cFEMenuScreen {
public:
    cFEUserProfEdit(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEUserProfEdit() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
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
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    static void OnNameTakenAnswer(int choice, cFEMenuScreen* owner);
    static void OnTypingCancelled();
    void SaveProfile();
    void ShowInfo();
    void ShowProfile();
    bool WarnIfNameTaken(const unsigned short* name);
    static void OnNameEntered(const unsigned short* text);
    void SetProfileName(const unsigned short* name);
    static void OnActivateAnswer(int choice, cFEMenuScreen* owner);
    void AskNext(int asksToSave);
    static void OnSaveAnswer(int choice, cFEMenuScreen* owner);

private:
    enum { COMMAND_ACCEPT, COMMAND_BACK };

    int mProfile;
    cFEGridGroup* mCell;
    cFETextButton* mConsoleName;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFETKeyboard* mKeyboard;
    cFEPopup* mPopup;
    int mIsEdit;
    cFETextList* mTeamList;
    cFEShapeList* mTeamShapes;
    int mPad;
    cFENavBar* mNavBar;
    int mSaves;
    int mUnk16C;
};

#endif

// feuserprofedit.h: USERPROFEDIT, one of the menu screens. The factory (0x800BCF98) builds
// cFEUserProfEdit for that name.
#ifndef FEUSERPROFEDIT_H
#define FEUSERPROFEDIT_H

#include "common/frontend/fescreen.h"

class cFEPopup;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextButton;
class cFETextList;

// Changes a user profile: its name, its league and its team. In progress.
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
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void Unk804E8B40();
    static void OnPopupClosed(int choice, int popup);
    void SaveProfile();
    void ShowInfo();
    void Unk804E8780();
    bool Unk804E8A30(const unsigned short*);
    static void OnNameEntered(const unsigned short* text, int unused);
    void SetProfileName(const unsigned short* name);
    static void OnActivateAnswer(int choice, cFEMenuScreen* owner);
    void Unk804E8E54(int value);
    static void OnSaveAnswer(int choice, cFEMenuScreen* owner);

private:
    int mProfile;
    cFEGridGroup* mCell;
    cFETextButton* mConsoleName;
    cFESpinGroup* mTeamSpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFEScreen* mKeyboard;
    cFEPopup* mPopup;
    int mUnk154;
    cFETextList* mTeamList;
    cFEShapeList* mTeamShapes;
    int mUnk160;
    cFENavBar* mNavBar;
    int mUnk168;
    int mUnk16C;
};

#endif

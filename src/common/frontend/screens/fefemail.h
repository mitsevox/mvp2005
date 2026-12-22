// fefemail.h: FEMAIL, one of the menu screens. The factory (0x800BCF98) builds cFEFEmail for that
// name.
#ifndef FEFEMAIL_H
#define FEFEMAIL_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The franchise's inbox: the messages, and their titles in a list next to them. In progress.
class cFEFEmail : public cFEMenuScreen {
public:
    cFEFEmail(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);
    virtual ~cFEFEmail() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    static void AskDelete(cFEMenuScreen* owner, int all);
    static void OnDeleteAnswer(int choice, cFEMenuScreen* owner);
    static void OnDeleteAllAnswer(int choice, cFEMenuScreen* owner);
    void Unk804AC114();
    void Unk804AC1C0();
    void AskOptions();
    static void Unk804AC348(int choice, cFEMenuScreen* owner);
    void Unk804AC564();
    void ShowFolderTitles();
    int Unk804ACAFC(int row);
    int Unk804ACD0C(int row);

private:
    cFEGridGroup* mCell;
    cFEGridGroup* mTitles;
    char mPad13C[0x4]; // Not read yet.
    int mFolder;
    char mPad144[0x88]; // Not read yet.
};

#endif

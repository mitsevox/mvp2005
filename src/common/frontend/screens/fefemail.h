// fefemail.h: FEMAIL, one of the menu screens. The factory (0x800BCF98) builds cFEFEmail for that
// name.
#ifndef FEFEMAIL_H
#define FEFEMAIL_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The franchise's inbox: the messages, and their titles in a list next to them.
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

    void AskWhatToDelete();
    static void OnWhatToDeleteAnswer(int choice, cFEMenuScreen* owner);
    static void AskDelete(cFEMenuScreen* owner, int all);
    static void OnDeleteAnswer(int choice, cFEMenuScreen* owner);
    static void OnDeleteAllAnswer(int choice, cFEMenuScreen* owner);
    void DeleteSelected();
    void DeleteAll();
    void AskOptions();
    static void OnOptionsAnswer(int choice, cFEMenuScreen* owner);
    void ShowFolder();
    void ShowFolderTitles();
    int GetFolderTitleId(int row);
    void PassEmail(int row);

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_BACK, COMMAND_DELETE = 2, COMMAND_OPTIONS };
    enum { MAX_EMAILS = 32 };

    cFEGridGroup* mCell;
    cFEGridGroup* mTitles;
    cFENavBar* mNavBar;
    int mFolder;           // an eFEEmailFolder
    int mRows[MAX_EMAILS]; // the rows in the inbox of the messages in the list
    int mLatestDay;        // the day of the newest message
    int mPlace;            // the message to select, or -1
};

#endif

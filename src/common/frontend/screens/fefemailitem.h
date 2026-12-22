// fefemailitem.h: FEMAILITEM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailItem for that name.
#ifndef FEFEMAILITEM_H
#define FEFEMAILITEM_H

#include "common/database/databaserows.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFENavBar;

// One message of the franchise's inbox, with or without a picture. In progress.
class cFEFEmailItem : public cFEMenuScreen {
public:
    cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEFEmailItem() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

    int GetNameHash(int row);
    static void OnDeleteAnswer(int choice, cFEMenuScreen* owner);
    void AskDelete();
    void Unk804AE660();
    void Unk804AE71C();
    void Unk804AE920();
    // Nothing has to be done once a message is closed.
    static void OnMessageClosed(int choice, cFEMenuScreen* owner) {}

private:
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGroup* mWithoutPicture;
    int mUnk140;
    DatabaseCompactRow mEmail;
};

#endif

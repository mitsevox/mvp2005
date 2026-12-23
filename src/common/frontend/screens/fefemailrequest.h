// fefemailrequest.h: FEMAILREQUEST, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailRequest for that name.
#ifndef FEFEMAILREQUEST_H
#define FEFEMAILREQUEST_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// A row of the list. In progress.
struct cRequestRow {
    int mKind;
    int mValue;
};

// The requests in the franchise's inbox, with the player that each one is about. In progress.
class cFEFEmailRequest : public cFEMenuScreen {
public:
    cFEFEmailRequest(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEFEmailRequest() {}

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);

    // Shows the player that the selected request is about.
    void ShowSelectedRequest();
    void Unk804AFCCC();
    void SetRow(int row, int value, int kind);

private:
    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mCell;
    cFEGridGroup* mCellGrid;
    cFEGroup* mPlayer;
    char mPad144[0x8]; // Not read yet.
    cRequestRow mRows[10];
    char mPad19C[0xB8]; // Not read yet.
};

#endif

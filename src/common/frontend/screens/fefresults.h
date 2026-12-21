// fefresults.h: FRESULTS, one of the menu screens. The factory (0x800BCF98) builds cFEFResults for
// that name.
#ifndef FEFRESULTS_H
#define FEFRESULTS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFETextList;

// The result of the user's game after it was played or simulated. In progress.
class cFEFResults : public cFEMenuScreen {
public:
    cFEFResults(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    int mUnk134;
    int mUnk138;
    cFETextList* mHomeTeamNames;
    cFETextList* mAwayTeamNames;
    cFEShapeList* mHomeLogos;
    cFEShapeList* mAwayLogos;
    cFEShapeList* mHomeStripes;
    cFEShapeList* mAwayStripes;
    cFEGridGroup* mResultsOption;
    char mPad158[0x4]; // Not read yet.
};

#endif

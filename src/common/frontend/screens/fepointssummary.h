// fepointssummary.h: POINTSSUMMARY, one of the menu screens. The factory (0x800BCF98) builds
// cFEPointsSummary for that name.
#ifndef FEPOINTSSUMMARY_H
#define FEPOINTSSUMMARY_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The points that the user has earned with a game. In progress.
class cFEPointsSummary : public cFEMenuScreen {
public:
    cFEPointsSummary(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Update();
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
    virtual bool Unk248(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    // Lists what the points of the selected row were given for.
    void ShowDetails(int row);

private:
    int mUnk134;
    cFEGridGroup* mPoints;
    cFEGridGroup* mInfo;
    cFEGridGroup* mTotals;
    char mPad144[0x4]; // Not read yet.
};

#endif

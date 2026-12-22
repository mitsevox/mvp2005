// febuyteamassets.h: BUYTEAMASSETS, one of the menu screens. The factory (0x800BCF98) builds
// cFEBuyTeamAssets for that name.
#ifndef FEBUYTEAMASSETS_H
#define FEBUYTEAMASSETS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The things that the owner can buy for the team. In progress.
class cFEBuyTeamAssets : public cFEMenuScreen {
public:
    cFEBuyTeamAssets(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEBuyTeamAssets() {}

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    cFEGridGroup* mGrid;
};

#endif

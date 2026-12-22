// feindcareerstats.h: INDCAREERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEIndCareerStats for that name.
#ifndef FEINDCAREERSTATS_H
#define FEINDCAREERSTATS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The career of one player, season by season. In progress.
class cFEIndCareerStats : public cFEMenuScreen {
public:
    cFEIndCareerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEIndCareerStats() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void Unk8050A8DC();
    void Leave();
    void Unk8050A970();
    void TogglePlayerInfo();

private:
    cFEGridGroup* mCell;
    char mPad138[0x8]; // Not read yet.
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    char mPad148[0x8]; // Not read yet.
    int mUnk150;
    int mUnk154;
    int mUnk158;
};

#endif

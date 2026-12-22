// feftodaysgame.h: FTODAYSGAME, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTodaysGame for that name.
#ifndef FEFTODAYSGAME_H
#define FEFTODAYSGAME_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShape;
class cFEShapeList;

// The next game of the user's franchise team: both line-ups, both starting pitchers and what the
// game means. In progress.
class cFEFTodaysGame : public cFEMenuScreen {
public:
    cFEFTodaysGame(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnBack(int pad);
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
    virtual void Unk230(int value, int value2);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    static void Unk804A7284(int choice, int screen);
    void Unk804A4558(int day);
    void Unk804A560C();
    void Unk804A5854(int value);

private:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    char mPad148[0xc8]; // Not read yet.
    int mUnk210;
    char mPad214[0x4]; // Not read yet.
    int mUnk218;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mLineupGrid;
    cFESpinGroup* mSpin;
    cFEGridGroup* mMatchupGrid;
    cFEShapeList* mUserTeamLogo;
    cFEShapeList* mWordmark;
    cFEShapeList* mColorBar;
    cFEShapeList* mGradient;
    cFEShape* mLargeFace;
    cFEShape* mFace;
    cFEGroup* mGameImpact;
    int mUnk248;
    int mUnk24C;
};

#endif

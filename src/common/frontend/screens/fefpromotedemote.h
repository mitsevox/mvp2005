// fefpromotedemote.h: FPROMOTEDEMOTE, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPromoteDemote for that name.
#ifndef FEFPROMOTEDEMOTE_H
#define FEFPROMOTEDEMOTE_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// Moves players up and down between two teams of the franchise's organization. In progress.
class cFEFPromoteDemote : public cFEMenuScreen {
public:
    cFEFPromoteDemote(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    static void Unk80488CD4(int choice, int screen);
    static void Unk80488CD8(int choice, int screen);

    // Fills the panel with the selected player.
    void ShowSelectedPlayer();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    void Unk80486800();
    void Unk80486D7C();
    void PickFromLeft(int row);
    void PickFromRight(int row);
    void Unk80487D44(int value, int value2);
    void Unk804881F4();
    static void OnMoveAnswer(int choice, cFEMenuScreen* owner);
    void AskMoveRight();
    void AskMoveLeft();
    void Unk80488A14();
    void Unk80488B74();
    void Unk80486650();
    bool IsActivePlayerShown();
    int IsPlayerInfoShown();
    static void Unk8048884C(int choice, cFEMenuScreen* owner);
    static void Unk80488930(int choice, cFEMenuScreen* owner);

private:
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mLeftGrid;
    cFEGridGroup* mRightGrid;
    cFEGroup* mLeftInfo;
    cFEGroup* mRightInfo;
    cFESpinGroup* mPromotionSpin;
    cFEGridGroup* mActiveGrid;
    int mUnk154;
    int mUnk158;
    int mUnk15C;
    int mUnk160;
    int mUnk164[25];
    int mUnk1C8[25];
    cFEShapeList* mLeftLogos;
    cFEShapeList* mLeftLogos2;
    cFEShapeList* mRightLogos;
    cFEShapeList* mRightLogos2;
    cFETextList* mLeftNames;
    cFETextList* mRightNames;
    cFESpinGroup* mOrganizationSpin;
    cFETextList* mTeamNames;
    cFEShapeList* mTeamLogos;
    int mUnk250;
    int mUnk254;
    int mUnk258;
    int mUnk25C;
    int mUnk260;
};

#endif

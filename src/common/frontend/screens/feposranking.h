// feposranking.h: POSRANKING, one of the menu screens. The factory (0x800BCF98) builds
// cFEPosRanking for that name.
#ifndef FEPOSRANKING_H
#define FEPOSRANKING_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPlayerInfoBar;

// The players of a league or a team, ranked at one position. In progress.
class cFEPosRanking : public cFEMenuScreen {
public:
    cFEPosRanking(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEPosRanking() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void SetActiveList(int list);
    void Refresh(int position);
    void Unk80459224();

    // Lights the list in use and the arrows that go with it.
    void LightActiveList();
    void Unk80458BA4(int position);
    int GetOtherList(int list);
    void Unk8045AB6C();
    void Unk8045AC2C();
    bool HasPlayer1();
    bool HasPlayer2();
    bool StepActiveGrid();

private:
    char mPad134[0x4]; // Not read yet.
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mRankings;
    cFEGridGroup* mRoster;
    cFESpinGroup* mPositionSpin;
    cFESpinGroup* mRosterSpin;
    int mActiveList;
    char mPad150[0x688]; // Not read yet.
};

#endif

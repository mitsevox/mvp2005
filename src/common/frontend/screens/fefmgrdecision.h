// fefmgrdecision.h: FMGRDECISION, one of the menu screens. The factory (0x800BCF98) builds
// cFEFMgrDecision for that name.
#ifndef FEFMGRDECISION_H
#define FEFMGRDECISION_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFESimProgress;
class cFEPopup;

// The franchise's main menu, one day after the other: play or simulate the day, manage the team,
// read the e-mail. In progress.
class cFEFMgrDecision : public cFEMenuScreen {
public:
    cFEFMgrDecision(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
    virtual void Unk290();

    void Unk8046D9E8();
    void OnDayChanged(int day);
    void Unk8046F048();
    void Unk8046F07C();
    void SetNextScreen(const char* name);
    void FindPopups();

    // Writes the day that is played next and the day before.
    void UpdateDates();
    void AskToQuit();
    void Unk8046DC84();
    void AskBeforeDay();
    void AskRosters();
    static void Unk8046E354(int choice, cFEMenuScreen* owner);
    static void Unk8046E39C(int choice, cFEMenuScreen* owner);
    static void Unk8046EC60(int choice, cFEMenuScreen* owner);
    static void Unk8046ED34(int choice, cFEMenuScreen* owner);
    void AskSimulatePlayoffs();
    void AskEndSeason();
    void AskEndPlayoffs();
    static void Unk8046EFB8(int choice, cFEMenuScreen* owner);
    void SimulatePlayoffs();
    void StartOffseason();
    void StartPlayoffs();
    void ShowPlayerProgress();
    static void OnSimulationDone(int cancelled, int value);
    // The question of AskToQuit has to be answered.
    static bool MayNotLeave() { return false; }
    void AskFixRoster(int team, int problem);
    static void Unk8046E2A8(int choice, cFEMenuScreen* owner);

private:
    int mUnk134;
    cFEGridGroup* mFranchiseGrid;
    cFEGroup* mFranchiseGroup;
    cFEPopup* mPopup;
    cFESimProgress* mSimulation;
    char mPad148[0x8]; // Not read yet.
    char mNextScreen[16];
    char mPad160[0xc]; // Not read yet.
};

#endif

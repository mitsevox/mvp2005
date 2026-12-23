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
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);
    virtual void Unk290();

    void Unk8046D9E8();
    void OnDayChanged();
    void SimulateToGame();
    void SimulateDay();
    void SetNextScreen(const char* name);
    void FindPopups();

    // Writes the day that is played next and the day before.
    void UpdateDates();
    void UpdateMenu();
    void TellWhoIsInPlayoffs();
    void AskToQuit();
    void RunCommand();
    void AskToLiftBudget();
    void AskRosters();
    static void OnBudgetAnswer(int choice, cFEMenuScreen* owner);
    static void OnRostersAnswer(int choice, cFEMenuScreen* owner);
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);
    static void OnEndStageAnswer(int choice, cFEMenuScreen* owner);
    void AskSimulatePlayoffs();
    void AskToStartOffseason();
    void AskToEndSpringTraining();
    static void OnSimulatePlayoffsAnswer(int choice, cFEMenuScreen* owner);
    void SimulatePlayoffs();
    void StartOffseason();
    void StartPlayoffs();
    void ShowPlayerProgress();
    static void OnSimulationDone(int cancelled, int value);
    // The question of AskToQuit has to be answered.
    static bool MayNotLeave() { return false; }
    // There is nothing to do after the message of TellWhoIsInPlayoffs.
    static void OnPlayoffsMessageClosed(int choice, cFEMenuScreen* owner) {}
    void AskFixRoster(unsigned int team, int problem);
    static void OnFixRosterAnswer(int choice, cFEMenuScreen* owner);

private:
    // What the first command of the menu does.
    enum eNextStep {
        STEP_PLAY_GAME,
        STEP_SIMULATE_DAY,
        STEP_START_OFFSEASON,
        STEP_START_PLAYOFFS,
        STEP_SIMULATE_PLAYOFFS,         // the user's clubs are not in the playoffs
        STEP_SIMULATE_REST_OF_PLAYOFFS, // they are out of them
        STEP_END_SPRING_TRAINING,
        STEP_END_CAREER
    };

    unsigned int mTeamToFix; // 0x134
    cFEGridGroup* mFranchiseGrid;
    cFEGroup* mFranchiseGroup;
    cFEPopup* mPopup;
    cFESimProgress* mSimulation;
    int mHasGame;  // 0x148 whether one of the user's four clubs plays today
    int mNextStep; // 0x14C
    char mNextScreen[16];
    char mPad160[0xc]; // Not read yet.
};

#endif

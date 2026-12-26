// fescenariooptions.h: SMARTOPTIONS with the stamp OPTIONS_SCENARIOEDIT. The factory
// (0x800BCF98) builds this version of the options menu for it; the name of the class is ours
// (evidence.tsv).
#ifndef FESCENARIOOPTIONS_H
#define FESCENARIOOPTIONS_H

#include "common/database/gamesettings.h"
#include "common/frontend/screens/fesmartoptions.h"

class cFETextList;
class cGameSettings;

// How fresh a starter still is in each inning, from 0 to 100, before a part of chance.
static const int sStamina[] = {90, 80, 70, 60, 50, 40, 30, 20, 10, 0};

// The situation that a game of the scenario mode starts from: the inning, the score, the count
// and the players who are on the field. The player can also have one made up.
class cFEScenarioOptions : public cFESmartOptions {
public:
    cFEScenarioOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFEScenarioOptions() {}

    virtual void OnExited();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnRowChanged(int row);

private:
    void ShowPossible(cFETextList* text, int possible);
    void PickStamina(cGameSettings* settings);
    void ShowWarning(int textId);
    static void OnWarningRead(int choice, cFEMenuScreen* screen);
    void CloseWarning();

    int mFirstPitcher; // who pitched for each side before the screen changed it
    int mSecondPitcher;
};

#endif

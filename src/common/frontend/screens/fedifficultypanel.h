// fedifficultypanel.h: the panel on which a side of a two-team screen picks how hard its game is.
// It has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEDIFFICULTYPANEL_H
#define FEDIFFICULTYPANEL_H

#include "common/frontend/fepanel.h"

class cFEShapeList;

// A list of the difficulties, with a line under it that says what the selected one is like.
class cFEDifficultyPanel : public cFEPanel {
public:
    cFEDifficultyPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFEDifficultyPanel();

    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnBeginFrame();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    virtual void Attach(cFEScreen* screen, int isHome, unsigned int team);
    virtual void CloseBack();
    virtual void CloseForward();
    virtual void Open();
    virtual void Confirm();
    virtual void Cancel();
    virtual void SetReady();
    virtual void ClearReady();
    virtual void Refresh();
    virtual void SetController(int pad);

private:
    void ShowDescription();
    int GetRandomRow(int count);

    cFEGridGroup* mList;
    int mUnk158;
    cFEShapeList* mLogo; // of the club, which the list shows again
    cFEShapeList* mTeamLogo;
    int mIsOpen;
};

#endif

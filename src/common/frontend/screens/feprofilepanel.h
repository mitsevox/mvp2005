// feprofilepanel.h: the panel of USERPROFPOPUP on which the user of a side picks a profile. It has
// no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEPROFILEPANEL_H
#define FEPROFILEPANEL_H

#include "common/frontend/fepanel.h"

// An extra panel: a list with "none" and the profiles, without those that other users have.
class cFEProfilePanel : public cFEPanel {
public:
    cFEProfilePanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEProfilePanel() {}

    virtual void Init();
    virtual void Update();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad) { return true; }
    virtual bool OnLeftReleased(int pad) { return true; }
    virtual bool OnRight(int pad) { return true; }
    virtual bool OnRightReleased(int pad) { return true; }
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    virtual void OpenExtra();
    virtual void CloseExtra();
    virtual int IsExtraDone();
    // Whether the popup shows its "at".
    virtual void SetShowsAt(bool showsAt) { mShowsAt = showsAt; }
    virtual bool GetShowsAt() { return mShowsAt; }

private:
    void Hide();
    // Writes the profiles into the list and selects the user's.
    void FillList();
    void UpdateRows();
    void ShowUserName();
    // Gives the user the selected profile.
    void Store();

    cFEGroup* mGroup;
    cFEGridGroup* mList;
    cFEText* mUserName;
    bool mShowsAt;
};

#endif

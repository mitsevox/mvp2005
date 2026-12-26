// fepanelstack.h: the panels of one side of a screen.
#ifndef FEPANELSTACK_H
#define FEPANELSTACK_H

#include "common/frontend/fepanel.h"

class cFEPanelScreen;

// The panels that one user goes through, in their order, and the extra panels that can open in
// front of them.
class cFEPanelStack {
public:
    typedef void (cFEScreen::*PanelFunction)();

    enum {
        MAX_PANELS = 5,
        MAX_EXTRAS = 2
    };

    cFEPanelStack();
    virtual ~cFEPanelStack() {}

    void Attach(cFEScreen* screen, int isHome, unsigned int team);
    void Enable(bool enabled);
    void SetPanelsEnabled(bool enabled);
    void ForEach(PanelFunction function);
    // The panel the user is at.
    cFEPanel* GetCurrent();
    void Update();
    bool IsAtLast();
    bool IsAtFirst();
    void Add(cFEPanel* panel);
    void GoForward();
    void GoBack();
    void Confirm();
    void Cancel();
    void GoTo(int index);
    void GoToFirst();
    void SetController(int pad);
    void AddExtra(int id, cFEPanel* panel);
    void OpenExtra(int id, cFEPanelScreen* screen);

    int IsEnabled() const { return mIsEnabled; }
    bool IsExtraOpen() const { return mExtra != -1; }
    int GetController() const { return mController; }

private:
    struct Extra {
        Extra() : mId(0), mPanel(0) {}

        int mId;
        cFEPanel* mPanel;
    };

    cFEPanel* mPanels[MAX_PANELS];
    Extra mExtras[MAX_EXTRAS];
    int mIsEnabled;
    int mCount;
    int mExtraCount;
    int mCurrent;
    int mExtra; // the one that is open, or -1
    int mController; // of the user; 5 is the computer and -1 is nobody
    cFEPanelScreen* mOwner; // told when the extra panel is closed
};

#endif

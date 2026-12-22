// feunpluggedctrl.h: UNPLUGGEDCTRL, the message that a controller was pulled out. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEUNPLUGGEDCTRL_H
#define FEUNPLUGGEDCTRL_H

#include "common/frontend/fepopup.h"

// Watches the controllers of the two sides of a game. When one of them is gone it stops the game
// and says which one, until that controller is back and presses its start button.
class cFEUnpluggedCtrl : public cFEOverlay {
public:
    cFEUnpluggedCtrl(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEUnpluggedCtrl();

    virtual bool OnButton4(int pad);
    virtual void Update();

    // Has the screen watch the controllers or leave them alone.
    static void SetWatching(cFEScreen* screen, bool isWatching);

private:
    void FindControllers();
    void ResumeGame();
    void PauseGame();
    void ShowController(int controller);

    enum { NO_CONTROLLER = 5 };

    unsigned short mUnk14C[200]; // 0x14C not used
    int mIsOff;                  // 0x2DC
    int mWasPaused;              // 0x2E0 the game stood still before the message came up
    int mMissing;                // 0x2E4 the controller that is gone
    int mControllers[2];         // 0x2E8 those of the two sides
};

#endif

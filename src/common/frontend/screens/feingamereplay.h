// feingamereplay.h: INGAMEREPLAY, the controls that are shown over an instant replay. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMEREPLAY_H
#define FEINGAMEREPLAY_H

#include "common/frontend/fescreen.h"

class cFEGroup;
class cFEShape;
class cFETextButton;
class cFETextList;
class cSceneReplay;

// Whether a replay is shown.
extern int gReplayActive;
inline void SetReplayActive(int isActive) {
    gReplayActive = isActive;
}

// The replay itself (cSceneReplay) reads the controller and tells the screen what to show. The
// preview of a ballpark uses the same screen to fly around.
class cFEIngameReplay : public cFEMenuScreen {
public:
    cFEIngameReplay(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual bool OnButton4(int pad);
    virtual bool OnButton2(int pad);
    virtual void GetNextScreen(char* name);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void Update();
    virtual void Unk238();
    virtual bool Unk248(int value);
    virtual bool CheckPointer(cFEScreen* screen);

    // The pictures of what can be done, in the order the replay counts them.
    enum {
        BUTTON_PAUSE,
        BUTTON_PLAY,
        BUTTON_FORWARD,
        BUTTON_FASTFORWARD,
        BUTTON_REWIND,
        BUTTON_FASTREWIND,
        BUTTON_HIDE,
        BUTTON_MOVETARGET,
        BUTTON_ROTATECAMERA,
        BUTTON_ZOOMOUT,
        BUTTON_ZOOMIN,
        BUTTON_EXIT,
        BUTTON_CAMERA,
        BUTTON_BAR,
        NUM_BUTTONS
    };

    enum { NUM_CAMERAS = 14 };

    // Lights one of the pictures while its button is held.
    void PressButton(int button, bool isPressed);
    // Shows the play picture or the pause picture.
    void ShowPlaying(bool isPaused);
    // Places the marker on the bar: 0 is the start of the replay and 1 its end.
    void SetTime(float time);

private:
    void ShowCamera();
    void ShowControls(bool isShown);
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);

    float mBarWidth; // the bar that shows how far the replay is
    float mBarScale; // 1 divided by its width
    int mBarLeft;
    int mBarRight;
    int mClicked;                      // set when the pointer picks the controls or brings them back
    int mIsLeaving;                    // never set
    int mIsPreview;                    // a ballpark is previewed
    int mFrames;                       // how many frames the screen has been up
    int mUnk154;                       // not used
    cFEElement* mButtons[NUM_BUTTONS]; // 0x158
    cFEElement* mPointed;              // 0x190 what the pointer picked
    cFETextButton* mShowButton;        // 0x194 never set
    cFEShape* mBar;                    // 0x198
    cSceneReplay* mReplay;             // 0x19C
    cFETextList* mCameraName;          // 0x1A0
    cFEGroup* mMoveButtons;            // 0x1A4 moving the camera, which only the free camera allows
    cFEGroup* mNoFreeCamera;           // 0x1A8 what covers them for the others
    cFEGroup* mControls;               // 0x1AC
};

#endif

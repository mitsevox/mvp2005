// febackimage.h: BACKIMAGE, one of the menu screens. The factory (0x800BCF98) builds cFEBackImage
// for that name.
#ifndef FEBACKIMAGE_H
#define FEBACKIMAGE_H

#include "common/frontend/fescreen.h"

class cFEScreenAnim;
class cFEShape;
class cFEShapeList;

// The picture behind the menus, which fades from one to the next. A layout with the animation
// EXTRA1 plays it over the picture again and again, in turn with EXTRA2 if it has that too, and can
// go to another picture each time.
class cFEBackImage : public cFEMenuScreen {
public:
    enum eState {
        STATE_FADING_IN,
        STATE_PLAYING, // one of the two animations
        STATE_WAITING, // for the next one
        STATE_STILL    // nothing more to do
    };

    cFEBackImage(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();

    void SetPicture(const char* name);
    void SetKeepsPicture(int value) { mKeepsPicture = value; }

private:
    // Fades to the picture that SetPicture named.
    void ShowPicture(float fadeSpeed);
    void SetState(int state);

    char mPictureName[12];
    cFEShape* mShape1;
    cFEShape* mShape2;
    bool mHasNewPicture;
    int mKeepsPicture;          // 0x14C the kind of game does not pick the picture
    int mPlaysFirst;            // 0x150 the animation in turn is the first of the two
    int mNextFrame;             // 0x154 when it starts, in frames of the menus
    int mOffFrame;              // 0x158 when the screen was turned off, 0 while it is on
    cFEScreenAnim* mFirstAnim;  // 0x15C
    cFEScreenAnim* mSecondAnim; // 0x160
    cFEShapeList* mMultiFade;   // 0x164 the pictures to go through, if the layout has any
    int mState;                 // 0x168
};

#endif

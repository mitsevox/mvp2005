// febackimage.h: BACKIMAGE, one of the menu screens. The factory (0x800BCF98) builds cFEBackImage
// for that name.
#ifndef FEBACKIMAGE_H
#define FEBACKIMAGE_H

#include "common/frontend/fescreen.h"

class cFEScreenAnim;
class cFEShape;
class cFEShapeList;

// The picture behind the menus, which fades from one to the next. In progress.
class cFEBackImage : public cFEMenuScreen {
public:
    cFEBackImage(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();

    void SetPicture(const char* name);
    void SetUnk14C(int value) { mUnk14C = value; }

private:
    char mPictureName[12];
    cFEShape* mShape1;
    cFEShape* mShape2;
    bool mHasNewPicture;
    int mUnk14C;
    int mUnk150;
    int mUnk154;
    int mUnk158;
    cFEScreenAnim* mUnk15C;
    cFEScreenAnim* mUnk160;
    cFEShapeList* mMultiFade;
    int mUnk168;
};

#endif

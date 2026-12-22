// fecntrlselect.h: CNTRLSELECT, where the controllers choose a side before a game. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FECNTRLSELECT_H
#define FECNTRLSELECT_H

#include "common/frontend/screens/fecontrollerselect.h"

// Every controller that is plugged in has a picture, which moves to the side its player picks:
// the home club on the right, the visitors on the left, or back between them.
class cFECntrlSelect : public cFEControllerSelect {
public:
    cFECntrlSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFECntrlSelect() {}

    virtual void ShowSide(int side, bool isOpen);
    virtual void LockSide(int side, int isLocked);
    virtual int FindController(int side);
    virtual int GetSide(int pad);
    virtual void Init();
    virtual void SetUp(cBackend* game);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void Update();

private:
    bool IsSideFree(int side);
    void SetSide(int pad, int side) { mControllers[pad].mSide = side; }

    struct cFEController {
        cFEController()
            : mIsPluggedIn(0), mIsLocked(0), mSide(-1), mX(0), mY(0), mLabelX(0), mLabelY(0) {}

        int mIsPluggedIn;
        int mIsLocked;
        int mSide; // -1 for neither
        int mX;    // where its picture and its label are when it has no side
        int mY;
        int mLabelX;
        int mLabelY;
    };

    int mUnk13C; // not used
    int mUnk140; // not used
    cFEController mControllers[4];
    int mRightX; // where they go on either side
    int mRightY;
    int mLeftX;
    int mLeftY;
    int mRightLabelX;
    int mRightLabelY;
    int mLeftLabelX;
    int mLeftLabelY;
};

#endif

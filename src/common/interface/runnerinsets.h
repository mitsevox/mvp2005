// runnerinsets.h: the three small pictures that follow the runners, one for each base, and the
// small diamond beside them that shows how far along the bases everyone is. The class's name and
// the file's are ours.
#ifndef RUNNERINSETS_H
#define RUNNERINSETS_H

#include "common/animation/animactor.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"

namespace EAGL { class TAR; }
class cPlayer;
class cPresentationView;
class cTPScene;

// The pictures of the runners that the scene keeps at +0x724.
class cRunnerInsets : public cAnimClient {
public:
    enum { NUM_INSETS = 3 };

    // The pictures drawn here.
    enum ePicture {
        PICTURE_BACKGROUND,
        PICTURE_DIMMED_FRAME,
        PICTURE_FRAME,
        PICTURE_BUTTON_X,
        PICTURE_BUTTON_B,
        PICTURE_BUTTON_Y,
        PICTURE_SPEED,
        PICTURE_DIAMOND,
        PICTURE_SELECTED_RUNNER,
        PICTURE_RUNNER,
        NUM_PICTURES
    };

    cRunnerInsets(cTPScene* scene);
    virtual ~cRunnerInsets();
    virtual void UpdateFrame();
    virtual void Update();

    // Whether the pictures are on the left of the screen, away from the ball and from the batter.
    bool IsOnLeft();
    // The runner in a picture, or 0.
    cPlayer* GetRunner(int inset);
    // Whether this is a moment to show the runners.
    bool IsAllowed();

private:
    void LoadPictures();
    void FindRunners();
    void MoveInsets();
    bool CanShow();
    bool PrepareToDraw();
    // Draws the background that the three pictures and the diamond are on.
    void DrawFrame();
    void DrawInsetFrames();
    void PlaceFrame();
    void DrawIcons();
    COORD2 GetButtonPosition(int inset);
    int GetButtonPicture(int inset);
    COORD2 GetSpeedIconPosition(int inset);
    void DrawRunnerMarks();
    int GetLastBase(cPlayer* runner);
    // Draws the empty diamond.
    void DrawDiamond();
    cFloatColor GetMarkColor(cPlayer* runner);
    // The top left corner of a picture, wherever it is on its way.
    COORD2 GetCorner(int inset);
    void SetVisible(int visible);

    cTPScene* mScene;                     // 0x24
    cPresentationView* mViews[NUM_INSETS]; // 0x28 the layers that the pictures are drawn in
    cPlayer* mWanted[NUM_INSETS];         // 0x34 the runner who belongs to each base
    cPlayer* mShown[NUM_INSETS];          // 0x40 the runner who is in the picture
    float mPlaces[NUM_INSETS];            // 0x4C where each picture is: its own number, or on
                                          //      the way to the next one's place
    char mPad58[4];                       // 0x58 unknown: nothing here reads it
    int mPicturesLoaded;                  // 0x5C
    COORD2 mDiamondCenter;                // 0x60
    COORD2 mFrameCenter;                  // 0x68

    static EAGL::TAR* sPictures[NUM_PICTURES];
    // The part of its texture that each picture takes up.
    static COORD4 sPictureAreas[NUM_PICTURES];
};

#endif

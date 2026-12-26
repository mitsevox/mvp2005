// fieldermarkers.h: what is drawn on the field and at the edge of the screen for the user who
// fields: the ring under the fielder they move, the ring where the ball comes down, the arrows to
// fielders the camera does not show, and the throw meter. The class's name and the file's are ours.
#ifndef FIELDERMARKERS_H
#define FIELDERMARKERS_H

#include "common/animation/animactor.h"
#include "realcore/realmath.h"

namespace EAGL { class TAR; }
class cFielderAI;
class cPlayer;
class cTPScene;

// 1 when the ball is to be fielded by the wall, else 0. It changes the color of the landing spot.
extern int gWallPlay;

// The marks for the fielders that the scene keeps at +0x728.
class cFielderMarkers : public cAnimClient {
public:
    // The pictures drawn here.
    enum ePicture {
        PICTURE_RING,
        PICTURE_ARROW,
        PICTURE_LANDING_SPOT,
        NUM_PICTURES
    };

    cFielderMarkers(cTPScene* scene);
    virtual ~cFielderMarkers();
    virtual void UpdateFrame();
    virtual void Update();

    // Takes every mark away, for a new game.
    void Reset();

    static EAGL::TAR* sPictures[NUM_PICTURES];
    // The part of its texture that each picture takes up.
    static COORD4 sPictureAreas[NUM_PICTURES];

private:
    // The fielders of the team in the field, and their AI.
    struct cFielders {
        enum { NUM_FIELDERS = 9 };

        // Forgets them.
        void Clear();
        // Looks up who plays each position now.
        void Find(cTPScene* scene);

        cPlayer* mPlayers[NUM_FIELDERS]; // 0x00 by position
        cFielderAI* mFielderAI;          // 0x24
    };

    void Clear();
    // Finds the pictures of the marks once their textures are there.
    void LoadPictures();
    // Has the overlays show nothing of the fielders.
    void HideMarks();
    // How high above the ground the rings are drawn, which the last selected fielder's ground says.
    void SetRingHeight(float height);
    float GetRingHeight();
    // Whether a user moves the fielders by hand.
    int HasUser();
    int DrawArrow(cPlayer* player, int kind, COORD3* place, float* angle);
    void ShowNextFielder();
    void DrawSelectedFielders();
    void DrawSecondFielders();
    void DrawLandingSpot();
    void ShowRelayMan();
    void UpdateCutoffThrow();
    // Take the button of the throw to the cutoff man off the screen, and put it there.
    void HideCutoffThrow();
    void ShowCutoffThrow();
    void HideThrowMeter();
    void UpdateThrowMeter();
    void PaintThrowMeter(cPlayer* thrower);

    cTPScene* mScene;      // 0x24
    int mUnk28;            // 0x28 cleared with the marks and not read here
    int mMeterShown;       // 0x2C the throw meter is on the screen
    int mThrower;          // 0x30 the position of the fielder whose throw it times, or -1
    int mUnk34;            // 0x34 -1 with no marks, and not read here
    int mCutoffThrower;    // 0x38 the position of who can throw to the cutoff man, or -1
    cFielders mFielders;   // 0x3C
    int mPicturesLoaded;   // 0x64
};

// Draws a ring on the ground.
void DrawFielderRing(const COORD3* position, int white, int, float size);
// How high above the ground to draw a ring, so that the ground does not hide it.
float GetRingGroundHeight(cTPScene* scene, COORD3 position);

#endif

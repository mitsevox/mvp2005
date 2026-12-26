// animationpreview.h: a page that plays ten seconds of one player's animation for the people who
// made the game, with the time and the camera on a controller. Nothing in this build starts it.
// The class's name and the file's are ours.
#ifndef ANIMATIONPREVIEW_H
#define ANIMATIONPREVIEW_H

#include "common/animation/animactor.h"

class cPlayer;
class cTPScene;

class cAnimationPreview : public cAnimClient {
public:
    cAnimationPreview();
    virtual ~cAnimationPreview() {}
    // Does what the state asks for.
    virtual void ClientSlot5();
    virtual void Update();
    // Takes the page off the screen.
    virtual void Stop();

    // The one preview, made when something first asks for it.
    static cAnimationPreview* Get();

    // The player whose animation is shown.
    cPlayer* GetPlayer() const { return mPlayer; }

private:
    enum eState {
        STATE_WAITING,  // until the scene is ready
        STATE_STARTING, // gives the player the animation
        STATE_PLAYING,  // the page is up
        STATE_SEEKING   // moves the clock to a moment of the animation
    };

    // One frame in each of the states.
    void UpdateWaiting();
    void UpdateStarting();
    void UpdateSeeking();
    void UpdatePlaying();
    float FindEvent(float frame, float direction);

    char mUnk24[0x200];  // 0x024 what the player's goal is given, which does nothing with it
    cPlayer* mPlayer;    // 0x224
    cTPScene* mPlayerScene; // 0x228 the scene that the player is in
    float mStartTime;    // 0x22C the part of the scene's clock that is shown, in seconds
    float mEndTime;      // 0x230
    int mSeekFrames;     // 0x234 how many more frames to seek
    float mSeekFrame;    // 0x238 the frame of the animation to seek
    int mState;          // 0x23C eState
    int mWaitFrames;     // 0x240 how many more frames to wait
    int mActive;         // 0x244
};

extern int gAnimationPreviewOn;

#endif

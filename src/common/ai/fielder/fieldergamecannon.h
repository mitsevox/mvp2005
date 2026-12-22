// fieldergamecannon.h: the throwing practice's cannon and its targets. A cannon at home plate
// shoots a ball at the shortstop, who throws it at five targets behind the plate. EA's file name for the
// cannon is fieldergamecannon.cpp; the class and member names here are ours.
#ifndef FIELDERGAMECANNON_H
#define FIELDERGAMECANNON_H

#include "common/animation/animactor.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"

class cTPScene;

// One target the fielder throws at. It leaves the field for a second when it is hit.
struct cThrowTarget {
    COORD3 mPosition;            // 0x00 the middle of the target, in inches
    COORD2 mSize;                // 0x0C y is how far from the middle a hit counts
    cFloatColor mColour;         // 0x14
    cPlane mPlane;               // 0x24 the plane the ball crosses to hit it
    int mShown;                  // 0x34 cleared while the target is down
    COORD3 mHitPoint;            // 0x38 where the last throw crossed the plane
    float mHitTime;              // 0x44 when that throw arrives, in scene seconds, or -99
    float mShowTime;             // 0x48 when the target comes back, in scene seconds, or -99
};

// The practice's targets. The scene owns them.
class cThrowTargets : public cAnimClient {
public:
    enum { kNumTargets = 5 };

    cThrowTargets(cTPScene* scene);
    virtual ~cThrowTargets();

    // Knocks a target down when the ball goes through it, and puts it back a second later.
    virtual void ClientSlot5();
    // The game draws nothing for the targets.
    virtual void ClientSlot13();

    void Restart();
    // The target a throw to a base is aimed at. Base -1 has one as well.
    COORD3 GetTargetForBase(int base);
    // Whether a target is down.
    int HasTargetDown() const { return mLastHit != -1; }

private:
    void Reset();

    cTPScene* mScene;            // 0x024 the scene that owns the targets
    cThrowTarget mTargets[kNumTargets]; // 0x028
    int mLastHit;                // 0x1A4 the target that is down, or -1
};

// The cannon that serves the ball. The scene owns it.
class cFielderGameCannon : public cAnimClient {
public:
    enum { kIdle, kTurning, kAimed };

    cFielderGameCannon(cTPScene* scene);
    virtual ~cFielderGameCannon();

    // Turns the barrel while the cannon is taking aim.
    virtual void ClientSlot5();
    virtual void ClientSlot13();

    void Restart();
    // Picks where the next ball goes and starts turning towards it.
    void PickShot();
    // Shoots once the barrel points the right way.
    void FireIfAimed();
    // Whether the barrel has reached the direction of the next shot.
    int IsAimed() const { return mState == kAimed; }

private:
    void Reset();
    COORD3 GetMuzzle(COORD3 direction);
    int TurnBarrel();
    void Fire();

    cTPScene* mScene;            // 0x24 the scene that owns the cannon
    COORD3 mPosition;            // 0x28 where it stands
    float mHeight;               // 0x34 height of the barrel's near end, in inches
    float mLength;               // 0x38 length of the barrel, in inches
    COORD3 mShotDirection;       // 0x3C where the next ball goes
    float mShotSpeed;            // 0x48 inches a second
    COORD3 mDirection;           // 0x4C where the barrel points now
    COORD3 mMuzzle;              // 0x58 the barrel's far end
    int mShotKind;               // 0x64 which of the six kinds of shot is next, or -1
    int mState;                  // 0x68 kIdle, kTurning or kAimed
};

#endif

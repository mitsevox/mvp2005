// linearchooser.h: cLinearChooser, the chooser that picks a player's animation by one number the
// type names (a turn's sharpness, a throw's distance, a speed, a style): its list gives each
// animation a range of that number. EA's file for it is not known; the header's path is ours.
// cLinearChooser is EA's name (its name string, whose hash is its type id); every other name is
// ours. In progress: Choose (0x802735F4) is written but not exact yet.
#ifndef LINEARCHOOSER_H
#define LINEARCHOOSER_H

#include "common/animation/chooser.h"

// One animation of the list and the range of the number it covers.
struct cLinearEntry {
    unsigned int mName;      // 0x0 HashString of the animation's name
    cAnimAsset* mAsset;      // 0x4 the record, once found
    float mMin;              // 0x8
    float mMax;              // 0xC
};

// The object with the vtable at 0x8065F9B0, which holds only its destructor; the linear chooser
// builds one on the stack around a point. Stand-in until the code that owns it is read.
class cUnk8065F9B0 {
public:
    cUnk8065F9B0(const COORD3& point) : mPoint(point) {}
    virtual ~cUnk8065F9B0() {}

    // Returns a point from player and the two points (0x8020D028).
    COORD3 Unk8020D028(cPlayer* player, COORD3 from, COORD3 to);

    char mPad04[0x4];        // 0x04 not read here
    COORD3 mPoint;           // 0x08
};

// The animations a cLinearChooser picks among, read from text: a count, then count
// "name,min,unused,max" entries, then the value a player with fixed animations uses, each ended
// by '#'.
class cLinearList : public cParsable {
public:
    cLinearList();
    virtual void Parse(const char* text, int size);
    virtual ~cLinearList();

    // Finds the records the entries name, once.
    void Resolve();
    // Picks the entry whose range holds value, or blends it with the entry below; a player with
    // fixed animations uses mFixedValue, and with place set the list then calls Unk8024D178(player)
    // and Unk8024D1A4 with the point 1080 from the player's position along the angle between the
    // player's +0x618 node and (value * 2 - 1) * pi. Returns 0 for an empty list, else 1.
    int Choose(cPlayer* player, float value, cChoice* choice, int place);

    int mCount;               // 0x04
    cLinearEntry* mEntries;   // 0x08
    char mPad0C[0x4];         // 0x0C unknown: not set by matched code
    int mNoBlend;             // 0x10 pick the entry whose range holds the value, never a blend
    int mResolved;            // 0x14
    float mFixedValue;        // 0x18 the value a player with fixed animations uses
};

// Picks an animation by the number its type names.
class cLinearChooser : public cChooser {
public:
    // The number the chooser reads ("type").
    enum {
        kSharpTurn,
        kThrowAngle,
        kThrowDist,
        kStartAngle,
        kStartSpeed,
        kAnimStyle,
        kBareHandStyle,
        kFielderCallBall,
        kLeadOffDist,
        kTeamMomentum,
        kStartAngleSnap,
        kDroppedBall,
        kStrafeType,
        kIdleIntensity,
        kByTheWallType,
        kIsBaseHome,
        kReadyToThrow,
        kOnPlaceRotation,
        kUmpireSignal,
        kStopAngle,
        kStopSpeed,
        kRunnerReachStyle,
        kRunnerSlideStyle,
        kStopAngleSnap,
        kHitByBall,
        kOnPlaceRotationIntensity,
        kLeadRetreatStyle,
        kShortReachDistance,
        kThrowAngleSnap,
        kRunnerReachIntensity,
        kDodgePitchType,
        kBullpenPitcherCatchType,
        kObviousHomeRun,
        kManualActionStick,
        kCatchPerformance,
        kCatchExtension,
        kThrowAngleSpecial,
        kLeftRightStickDifference,
        kRightStick,
        kIsBaserunner,
        kUseStartToStrafe,
        kManualWallClimbRunning,
        kManualRunStretch,
        kManualStandStretch,
        kPitcherWalkbackStyle,
        kBattedBallSpeed,
        kManualRunSlide,
        kTagBaseStyle,
        kUseOBStretchTag,
        kSwingClassification,
        kCatcherUrgentPlay,
        kDoublePlaySide,
        kManualWallClimbStanding
    };

    cLinearChooser();
    virtual ~cLinearChooser() {}
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0xF8EB0036; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context);
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // True when the ball is farther than the context's player from the object the scene's +0x54C
    // record points to (0x80273498).
    int IsPlayerCloser(cChooseContext* context);

    // "cLinearChooser".
    static const char* sName;

    int mState;               // 0x04
    int mType;                // 0x08 one of the enum above
    cLinearList mList;        // 0x0C
};

#endif

// circlechooser.h: cCircleChooser, the chooser that picks a player's animation by an angle: a
// step's direction, a turn, the direction of a catch. Its list sets animations around a circle
// and picks the one nearest the angle (the list can also blend the two around it). EA's file
// for it is not known; the header's path is ours. cCircleChooser is EA's name (its name string,
// whose hash is its type id); every other name is ours.
#ifndef CIRCLECHOOSER_H
#define CIRCLECHOOSER_H

#include "common/animation/chooser.h"

// One animation on the circle: its name, the record found for it, and where it sits.
struct cCircleEntry {
    unsigned int mName;      // 0x0 HashString of the animation's name
    cAnimAsset* mAsset;      // 0x4 the record, once found
    float mAngle;            // 0x8 its place on the circle, in turns (0 to 1)
};

// The animations a cCircleChooser sets around the circle, read from text: a count, then
// "name,angle" pairs, then the angle a player with fixed animations uses, each ended by '#'.
class cCircleList : public cParsable {
public:
    cCircleList();
    virtual void Parse(const char* text, int size);
    virtual ~cCircleList();

    // Finds the records the entries name, once.
    void Resolve();
    // Picks the entry nearest angle (in turns, 0 to 1), or blends the two around it; returns 1
    // for a repeat of the last angle, a blend, or a list of one, else 0.
    int Choose(cPlayer* player, float angle, cChoice* choice);

    int mCount;               // 0x04
    cCircleEntry* mEntries;   // 0x08
    float mLastAngle;         // 0x0C the angle of the last choice, 99999 before the first
    cAnimAsset* mFrom;        // 0x10 the last choice, kept for a repeat
    cAnimAsset* mTo;          // 0x14
    float mFromWeight;        // 0x18
    float mToWeight;          // 0x1C
    int mAssetCount;                // 0x20 1 for one animation, 2 for a blend of two
    float mFixedAngle;        // 0x24 the angle a player with fixed animations uses
    int mNoBlend;             // 0x28 pick the nearest entry, never a blend
    int mResolved;            // 0x2C
};

// Picks an animation by an angle the type names: where a small step goes, how far it turns,
// which way a catch or a strafe goes.
class cCircleChooser : public cChooser {
public:
    // The angle the chooser reads ("type").
    enum {
        kSmallStepDirection,
        kSmallStepRotation,
        kMedDistLocDirection,
        kCatchDirection,
        kRecoverAfterDiving,
        kStrafingDirection
    };

    cCircleChooser();
    virtual ~cCircleChooser() {}
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0x3DF2690D; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context);
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // "cCircleChooser".
    static const char* sName;

    int mState;               // 0x04 -1 while choosing; 2, or 0 for a strafe, after
    int mType;                // 0x08 one of the enum above
    cCircleList mList;        // 0x0C
};

#endif

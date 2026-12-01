// handchooser.h: cHandChooser, the chooser that picks the animation listed for the player's hand,
// "Left" or "Right". EA's file for it is not known; the header's path is ours. cHandChooser is
// EA's name (its name string, whose hash is its type id); every member name is ours.
#ifndef HANDCHOOSER_H
#define HANDCHOOSER_H

#include "common/animation/chooser.h"

// Picks the animation its list pairs with "Left" when the player's scene slot 4 answers nonzero,
// else with "Right".
class cHandChooser : public cChooser {
public:
    cHandChooser();
    virtual ~cHandChooser();
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0xC8316BB6; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) { return 0; }
    // Chooses again with 1 as the first number.
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    // The number of listed animations.
    virtual int ChooserSlot15() { return mPairs.Count(); }
    // Entry index's animation.
    virtual cAnimAsset* ChooserSlot16(int index);
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // Looks the list's names up, once.
    void Resolve();

    // "cHandChooser".
    static const char* sName;
    // HashString("Left") and HashString("Right"), set by the first constructor.
    static unsigned int sLeft;
    static unsigned int sRight;

    int mResolved;               // 0x04 set once the list's names are looked up
    cAnimPairList mPairs;        // 0x08
};

#endif

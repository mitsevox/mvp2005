// pitchchooser.h: cPitchChooser, the chooser that picks a pitcher's animation for pitching from the
// stretch or from the full windup ("Stretch" or "Stand"). EA's file for it is not known; the
// header's path is ours. cPitchChooser is EA's name (its name string, whose hash is its type id);
// every member name is ours.
#ifndef PITCHCHOOSER_H
#define PITCHCHOOSER_H

#include "common/animation/chooser.h"

// The first of the three objects the player owns at 0x618, as the pitch chooser reads it.
// In progress: a stand-in until what builds those objects is read.
class cPlayerNode618 : public cLibNode {
public:
    // Returns +0x888 (0x80382BB8, library code outside the animation object): an angle in
    // radians, which the linear chooser's list measures a heading against.
    float GetHeading();

    char mPad0C[0x874];          // 0x00C not read here
    cScene* mScene;              // 0x880 the scene the pitch chooser reads
};

// Picks the animation its list pairs with "Stretch" when the pitcher works from the stretch, else
// with "Stand".
class cPitchChooser : public cChooser {
public:
    cPitchChooser();
    virtual ~cPitchChooser();
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0x19A55653; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) { return 0; }
    // Chooses again with 1 as the first number.
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context) {
        return Choose(choice, context, 1, 0, 0, 0);
    }
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // "cPitchChooser".
    static const char* sName;
    // HashString("Stretch") and HashString("Stand"), set by the first constructor.
    static unsigned int sStretch;
    static unsigned int sStand;

    int mResolved;               // 0x04 set once the list's names are looked up
    cAnimPairList mPairs;        // 0x08
};

#endif

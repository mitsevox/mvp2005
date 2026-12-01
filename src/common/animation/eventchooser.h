// eventchooser.h: cEventChooser, the chooser that picks the animation listed for a game event.
// EA's file for it is not known; the header's path is ours. cEventChooser is EA's name (its name
// string, whose hash is its type id); every member name is ours.
#ifndef EVENTCHOOSER_H
#define EVENTCHOOSER_H

#include "common/animation/chooser.h"

// Picks the animation its list pairs with the event id Choose is given as its last number.
class cEventChooser : public cChooser {
public:
    cEventChooser();
    virtual ~cEventChooser();
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    // Chooses again for event d with 2 as the first number.
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d) {
        return Choose(choice, context, 2, 0, 0, d);
    }
    // Chooses again with 3 as the first number.
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) {
        return Choose(choice, context, 3, 0, 0, 0);
    }
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // "cEventChooser".
    static const char* sName;
    // HashString(sName).
    static unsigned int sTypeId;

    int mResolved;               // 0x04 set once the list's names are looked up
    cAnimPairList mPairs;        // 0x08
};

#endif

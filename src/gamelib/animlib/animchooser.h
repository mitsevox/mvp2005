// animchooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records). Its own code is in
// the animation library (gamelib/animlib/animation/chooser.cpp). The file name and the names are
// ours (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_ANIMCHOOSER_H
#define GAMELIB_ANIMLIB_ANIMCHOOSER_H

#include "gamelib/tunables.h"

class cAnimAsset;
class cChooseContext;
struct cChoice;

// Which of a chooser's ways of choosing an animation asks for.
enum eChooseMode {
    kChooseFirst = 0,
    kChooseAgain = 1,
    kChooseUpdate = 3
};

// A tuning record that picks an animation.
class cChooser : public cTunables {
public:
    cChooser(unsigned int typeId) : cTunables(typeId) {}
    cChooser(const char* name) : cTunables(name) {}

    // Chooses for the first time: Choose(choice, context, kChooseFirst, b, c, 0).
    virtual int Choose(cChoice* choice, cChooseContext* context, int b, int c);
    // Picks an animation when an event of the one that plays asks for it. Most choosers do not.
    virtual int ChooseForEvent(cChoice* choice, cChooseContext* context, int event) { return 0; }
    // Picks again while the animation plays.
    virtual int UpdateChoice(cChoice* choice, cChooseContext* context) = 0;
    // Picks the animation for a slot that has just come into use.
    virtual int ChooseAgain(cChoice* choice, cChooseContext* context) {
        return UpdateChoice(choice, context);
    }
    // How many animations the chooser lists, and one of them.
    virtual int GetAssetCount() { return 0; }
    virtual cAnimAsset* GetAssetAt(int index) { return 0; }
    // Picks an animation for the context's player into *choice; returns Finish's answer.
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) = 0;

protected:
    // The shared end of every Choose; returns what the chooser it hands on to returns.
    int Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);
};

#endif

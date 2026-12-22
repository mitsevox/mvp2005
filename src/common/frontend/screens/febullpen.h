// febullpen.h: BULLPEN, the pitchers who warm up.
#ifndef FEBULLPEN_H
#define FEBULLPEN_H

#include "common/frontend/fescreen.h"

class cFEShape;
class cFEShapeList;
class cFEText;
class cFETextList;
class cPlayer;

// The one or two pitchers who are getting ready: how warm or tired each is, and how good his
// pitches are.
class cFEBullpen : public cFEMenuScreen {
public:
    cFEBullpen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

private:
    void ShowPitcher(int place, cPlayer* player);

    enum { NUM_PITCHERS = 2, NUM_PITCHES = 5 };

    // A line with a pitch that he throws.
    struct Pitch {
        cFEGroup* mGroup;
        cFETextList* mName;
        cFEShape* mBar;
    };

    // What the layout has for one of the pitchers.
    struct Pitcher {
        Pitch mPitches[NUM_PITCHES];
        int mPitchBarWidth;
        cFEGroup* mGroup;
        cFEShapeList* mPitchTypes;
        cFEText* mName;
        cFEElement* mReadinessBar;
        cFEElement* mReadinessText;
        cFEText* mNumber;
        int mReadinessBarWidth;
    };

    Pitcher mPitchers[NUM_PITCHERS]; // the right one is the first
};

#endif

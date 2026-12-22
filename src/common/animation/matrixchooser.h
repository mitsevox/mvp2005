// matrixchooser.h: cMatrixChooser, the chooser that picks a player's animation by two numbers at
// once: where a swing or a pitch is, where a catch is made, how a runner moves. Its list
// (choicevalues.h) sets animations at points of a square and blends the ones around the pair of
// numbers. cMatrixChooser is EA's name (its name string, whose hash is its type id); EA's file for
// it is not known, and every other name is ours.
#ifndef MATRIXCHOOSER_H
#define MATRIXCHOOSER_H

#include "common/animation/chooser.h"
#include "common/animation/choicevalues.h"

// Where an animation of the list catches the ball, packed small.
struct cCatchPoint {
    signed char mX;         // 0x0 the glove, from the player or the base, in steps of 2 inches
    signed char mY;         // 0x1
    signed char mZ;         // 0x2
    unsigned char mTime;    // 0x3 from the animation's start, in 60ths of a second
    unsigned char mListX;   // 0x4 the entry's position in the list, 0 to 1 as 0 to 255
    unsigned char mListY;   // 0x5
};

class cMatrixChooser : public cChooser {
public:
    // The pair of numbers the chooser reads ("type"). EA's list names the first three "-".
    enum {
        kUnused0,
        kUnused1,
        kUnused2,
        kSwing,
        kDirectionalCatch,
        kRun,
        kPopFlyCatch,
        kCatch,
        kBackCatch
    };

    cMatrixChooser();
    virtual ~cMatrixChooser() {}
    virtual void Register();
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0x42D34230; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context);
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    void RepositionCatches(cChooseContext* context);
    int FindCatchPoints(cChooseContext* context, cCatchPoint* points);
    int FindRunSpeeds(cChooseContext* context, float* speeds);

    // "cMatrixChooser".
    static const char* sName;

    int mState;                    // 0x04 -1 while choosing; what Choose left it at decides the
                                   //      next call's first number
    int mType;                     // 0x08 one of the enum above
    cChoiceValueList mList;        // 0x0C
    bool mRepositionCatchesX;      // 0x54 take each catch's first number from its animation
    bool mRepositionCatchesY;      // 0x58 take each catch's second number from its animation
    int mCatchesRepositioned;      // 0x5C set once the list's numbers are final
};

// How fast the player runs in the second number of a kRun list, 0 standing still.
float GetRunSpeedRatio(cChooseContext* context);
// How fast the player moves in one of the run list's animations, slowest first.
float GetRunAnimationSpeed(cPlayer* player, int run, int);

#endif

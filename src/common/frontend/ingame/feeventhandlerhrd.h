// feeventhandlerhrd.h: the events of the home run showdown and of its like, where the players hit
// for distance. The names are ours (evidence.tsv), after EA's feeventhandlerbmg2.cpp.
#ifndef FEEVENTHANDLERHRD_H
#define FEEVENTHANDLERHRD_H

#include "common/frontend/ingame/feeventhandler.h"
#include "common/frontend/ingame/feshowdownscore.h"

class cBallActor;
class cFEGroup;
class cFEScreen;
class cFEScreenAnim;

// Adds up how far a player hits and shows it.
class cFEEventHandlerDistance : public cFEEventHandler, public cShowdownScore {
public:
    cFEEventHandlerDistance(int index, cTPScene* scene)
        : cFEEventHandler(index, scene), mDistanceSet(0), mDistanceAnim(0), mBallHit(0), mScreen(0),
          mDistanceGroup(0), mTotalGroup(0)
    {
        OnScreenClosed();
        Reset();
    }
    virtual ~cFEEventHandlerDistance() {}

    virtual void* GetInterface(int id);
    virtual void Init() { SetGoal(); }
    virtual void Reset();
    virtual void Update();
    virtual void OnScreenOpened();
    virtual void OnScreenClosed();
    virtual int OnEvent(int event, cGameEvent* payload, int value);
    virtual int Show(int view);

    // Writes the feet of all balls so far.
    virtual void ShowTotal(cFEGroup* group);
    // Writes the feet of one ball.
    virtual void ShowDistance(cFEGroup* group, cBallActor* ball) {}
    // Sets the feet that win.
    virtual void SetGoal() = 0;
    // Counts the shown feet up, and ends the game once they reach the goal.
    virtual void UpdateScore();
    // The screen over the game, or 0 when it goes away.
    virtual void SetScreen(cFEScreen* screen) { mScreen = screen; }

protected:
    cFEScreenAnim* mDistanceSet;  // 0x2C puts the distance where it starts
    cFEScreenAnim* mDistanceAnim; // 0x30
    int mBallHit;                 // 0x34 a ball is in the air
    cFEScreen* mScreen;           // 0x38 the screen over the game while it is up
    cFEGroup* mDistanceGroup;     // 0x3C
    cFEGroup* mTotalGroup;        // 0x40
};

// The home run showdown: home runs that add 100 feet, strikes that cost feet, and every fifth pitch
// a money ball that counts twice.
class cFEEventHandlerHRD : public cFEEventHandlerDistance {
public:
    cFEEventHandlerHRD(int index, cTPScene* scene) : cFEEventHandlerDistance(index, scene) {}
    virtual ~cFEEventHandlerHRD() {}

    virtual int IsHRD() { return 1; }
    virtual void Reset();
    virtual void OnScreenOpened();
    virtual void OnScreenClosed();
    virtual int OnEvent(int event, cGameEvent* payload, int value);
    virtual void ShowDistance(cFEGroup* group, cBallActor* ball);
    virtual void SetGoal();
    virtual void UpdateScore();

private:
    int mMoneyBall;                // 0x44 the pitch counts twice
    cFEScreenAnim* mHomeRunAnim;   // 0x48
    cFEScreenAnim* mStrikeAnim;    // 0x4C
    cFEScreenAnim* mMoneyBallOn;   // 0x50
    cFEScreenAnim* mMoneyBallOff;  // 0x54
    cFEScreenAnim* mMoneyBallWin;  // 0x58
};

#endif

// scene.h: cScene, the scene the AI objects read the game's situation from. The class
// name is ours, read from EA's file name scenes/scene.cpp (its asserts' __FILE__), which holds the
// functions called on it; this header's own path is not in the binary.
// In progress: the layout is unknown; only the members matched code reads are declared. Owner: the
// ai_all object (scene.cpp is in it); other objects add only what they read.
#ifndef SCENE_H
#define SCENE_H

#include "realcore/realmath.h"

// The ballpark's collision geometry as the AI sees it. The class and member names are ours.
// In progress: only the ray test fielder code calls is declared.
class cCollider {
public:
    // Casts a ray between the points from and to and returns the first hit in hit, in inches. The
    // other outputs are unknown; the fielder reads none of them.
    void CastRay(const COORD3* from, const COORD3* to, float*, COORD3* hit, COORD3*, float*, float*,
                 float);

    void* mUnk0;  // 0x0 passed on to the ray test (0x802C0888); what it points to is unknown
};

class cRandomGenerator;
class cDefStrategyMgr;
class cPlayer;

// The record at +0x3A4 of what the scene's +0x700 points to. In progress: its type and every
// other member are unknown.
struct cSceneUnk3A4 {
    char mPad0[0x128];           // 0x000 layout unknown
    int mInt128;                 // 0x128 unknown use: the signature chooser compares it with 5
};

// What the scene's +0x700 points to. In progress: its type and every other member are unknown.
struct cSceneUnk700 {
    char mPad0[0x3A4];           // 0x000 layout unknown
    cSceneUnk3A4* mUnk3A4;       // 0x3A4
    char mPad3A8[0x1C];          // 0x3A8 layout unknown
    cDefStrategyMgr* mDefStrategy;  // 0x3C4 the defense's alignment choices
};

class cScene {
public:
    char mPad0[0x4C];            // 0x000 layout unknown
    unsigned int mFrameCount;    // 0x04C frames counted at 60 Hz; the runner times windows by it
    char mPad50[0x504];          // 0x050 layout unknown
    cRandomGenerator* mRandom;   // 0x554 the generator the choosers draw from
    char mPad558[0x104];         // 0x558 layout unknown
    cPlayer* mPlayers[13];       // 0x65C the players by field slot; 9..12 are the runners
    char mPad690[0x2C];          // 0x690 layout unknown
    cCollider* mCollider;        // 0x6BC the ballpark the fielders measure their spots against
    char mPad6C0[0x34];          // 0x6C0 layout unknown
    int mMode;                   // 0x6F4 the scene's kind; batter compares it with 2 and 3, the
                                 //       signature chooser with 1
    char mPad6F8[0x8];           // 0x6F8 layout unknown
    cSceneUnk700* mUnk700;       // 0x700 unknown use: the signature chooser reads it

    // The player in a field slot, or 0 past slot 12 (a negative slot counts as past it).
    cPlayer* GetPlayer(int slot) {
        if ((unsigned int)slot <= 12)
            return mPlayers[slot];
        return 0;
    }
};

#endif

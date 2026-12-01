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

class cScene {
public:
    char mPad0[0x6BC];     // 0x000 layout unknown
    cCollider* mCollider;  // 0x6BC the ballpark the fielders measure their spots against
    char mPad6C0[0x34];    // 0x6C0 layout unknown
    int mMode;             // 0x6F4 the scene's kind; batter compares it with 2 and 3
};

#endif

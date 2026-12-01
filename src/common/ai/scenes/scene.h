// scene.h: cScene, the scene the AI objects read the game's situation from. The class
// name is ours, read from EA's file name scenes/scene.cpp (its asserts' __FILE__), which holds the
// functions called on it; this header's own path is not in the binary.
// In progress: the layout is unknown; only the members matched code reads are declared. Owner: the
// ai_all object (scene.cpp is in it); other objects add only what they read.
#ifndef SCENE_H
#define SCENE_H

class cRandomGenerator;

class cScene {
public:
    char mPad0[0x554];           // 0x000 layout unknown
    cRandomGenerator* mRandom;   // 0x554 the generator the choosers draw from
    char mPad558[0x19C];         // 0x558 layout unknown
    int mMode;                   // 0x6F4 the scene's kind; batter compares it with 2 and 3
};

#endif

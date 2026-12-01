// scene.h: cScene, the scene the AI objects read the game's situation from. The class
// name is ours, read from EA's file name scenes/scene.cpp (its asserts' __FILE__), which holds the
// functions called on it; this header's own path is not in the binary.
// In progress: the layout is unknown; only the members matched code reads are declared. Owner: the
// ai_all object (scene.cpp is in it); other objects add only what they read.
#ifndef SCENE_H
#define SCENE_H

class cRandomGenerator;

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
};

class cScene {
public:
    char mPad0[0x554];           // 0x000 layout unknown
    cRandomGenerator* mRandom;   // 0x554 the generator the choosers draw from
    char mPad558[0x19C];         // 0x558 layout unknown
    int mMode;                   // 0x6F4 the scene's kind; batter compares it with 2 and 3, the
                                 //       signature chooser with 1
    char mPad6F8[0x8];           // 0x6F8 layout unknown
    cSceneUnk700* mUnk700;       // 0x700 unknown use: the signature chooser reads it
};

#endif

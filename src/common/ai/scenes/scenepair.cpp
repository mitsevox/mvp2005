// scenepair.cpp: the client that owns two others. The file name is ours; its place between the
// practice's steps and the game's comes from the order of the functions.
#include "common/ai/scenes/scenepair.h"
#include "eagl/eaglanim.h"

// Takes both scenes down, and then the pool that their animations came from.
cScenePair::~cScenePair()
{
    for (int i = 0; i < kSceneCount; ++i) {
        delete mScenes[i];
        mScenes[i] = 0;
    }
    EAGLAnim::ResetPool();
}

// nodesource.h: how an animation is played, and where the nodes of a skeleton are. The file name and
// the names are ours (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_NODESOURCE_H
#define GAMELIB_ANIMLIB_NODESOURCE_H

#include "realcore/realmath.h"

// Playback defaults shared by animation info and the active playback record. In progress.
struct cAnimPlaybackSettings {
    void Reset();
    // Leaves the current settings in place when no source is supplied.
    void CopyFrom(const cAnimPlaybackSettings* other);
    // Meant for the settings of a further animation that is blended in; they are ignored.
    void Combine(const cAnimPlaybackSettings* other);

    float mDataRate;
    char mLoop;
    char mPad05[3]; // Padding or packed playback fields remain unresolved.
    bool mMirror;
};

// Tells where the nodes of a skeleton are.
class cNodeSource {
public:
    virtual ~cNodeSource() {}
    // Any of the three results can be left out.
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat) = 0;
};

#endif

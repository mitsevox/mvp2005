// posetrack.h: the two saved samples that a track of a client is between. The clients whose samples
// cannot be blended have no more than this for each track. The name is ours (evidence.tsv).
#ifndef POSETRACK_H
#define POSETRACK_H

struct cPoseTrack {
    const unsigned int* mFrom;
    const unsigned int* mTo;
    float mWeight;
};

#endif

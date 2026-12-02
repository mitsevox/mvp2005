#ifndef SCENEPRIVATE_H
#define SCENEPRIVATE_H

class cSceneObject;

// A scene actor and the art asset key used to order it.
struct cSceneSortEntry {
    cSceneObject* mObject;
    char mKey[16];
};

// Map a tuning weight to a value between the two endpoints.
inline float InterpolateSceneValue(float low, float weight, float high)
{
    return low + weight * (high - low);
}

#endif

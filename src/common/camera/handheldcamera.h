#ifndef HANDHELDCAMERA_H
#define HANDHELDCAMERA_H

#include "realcore/realmath.h"

class cCameraView;
class cTunables;

// Tunable handheld-camera jitter. The retail registration names the seven fields.
class cCameraHandheldSettings {
public:
    cCameraHandheldSettings();
    void Register(cTunables* tunables);
    // Shakes the angles of a view, unless the game is paused.
    void AddJitter(COORD3* angles, cCameraView* view, int track);

private:
    bool mHandheldJitter;          // 0x00
    float mJitterPitchRand;        // 0x04
    float mJitterPitchAmplitude;   // 0x08
    float mJitterPitchFrequency;   // 0x0C
    float mJitterHeadingRand;      // 0x10
    float mJitterHeadingAmplitude; // 0x14
    float mJitterHeadingFrequency; // 0x18
};

#endif

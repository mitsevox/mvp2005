#ifndef HANDHELDCAMERA_H
#define HANDHELDCAMERA_H

class cTunables;

// Tunable handheld-camera jitter. The retail registration names the seven fields.
class cCameraHandheldSettings {
public:
    cCameraHandheldSettings();
    void Register(cTunables* tunables);

private:
    bool mHandheldJitter;
    float mJitterPitchRand;
    float mJitterPitchAmplitude;
    float mJitterPitchFrequency;
    float mJitterHeadingRand;
    float mJitterHeadingAmplitude;
    float mJitterHeadingFrequency;
};

#endif

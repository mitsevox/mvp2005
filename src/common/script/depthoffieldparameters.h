#ifndef DEPTH_OF_FIELD_PARAMETERS_H
#define DEPTH_OF_FIELD_PARAMETERS_H

#include "gamelib/tunables.h"

// One named setting of the lens: what is in focus and how much the rest blurs.
class cDepthOfFieldParameters : public cTunables {
public:
    cDepthOfFieldParameters();
    virtual void Register();
    // Returns the depth-of-field record name held by the tuning system.
    virtual const char* GetName() { return sName; }
    // Identifies depth-of-field records in the tuning list.
    virtual unsigned int GetTypeId() { return 0x37EF0C2A; }
    virtual cTunables* Create();
    static cDepthOfFieldParameters* Find(unsigned int name);

    void SetIsActive(bool isActive) { mIsActive = isActive; }
    void SetFocalLength(float focalLength) { mFocalLength = focalLength; }
    void SetAperture(float aperture) { mAperture = aperture; }
    void SetFocusDistance(float focusDistance) { mFocusDistance = focusDistance; }
    void SetBlurStrength(float blurStrength) { mBlurStrength = blurStrength; }

private:
    static const char* sName;

    void Reset();

    bool mIsActive;
    float mFocalLength;
    float mAperture;
    bool mCameraTargetIsFocDist;
    float mFocusDistance;
    float mBlurStrength;
};

#endif

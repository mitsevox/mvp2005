// stadiumrender.h: how a ballpark is drawn. The file name is ours.
#ifndef STADIUMRENDER_H
#define STADIUMRENDER_H

#include "gamelib/tunables.h"
#include "common/render/fog.h"

// The tuning record of a ballpark's fog and of what its cameras show sharply. The class's name and its
// members' names are EA's, from GetName and Register.
class cBeastStadiumRender : public cTunables {
public:
    cBeastStadiumRender();
    virtual ~cBeastStadiumRender();
    virtual void Register();
    virtual const char* GetName() { return "cBeastStadiumRender"; }
    virtual unsigned int GetTypeId() { return 0x10B3208E; }
    virtual cTunables* Create();
    // Takes over the fog's colour.
    virtual void OnLoaded(unsigned int nameHash);

    // The ballpark's record.
    static cBeastStadiumRender* Get();

    bool IsFogEnabled() const { return mEnableFog; }
    const cFogSettings* GetFog() const { return &mFog; }

private:
    bool mIsActive;              // 0x04 the depth of field, which nothing reads from here
    float mFocalLength;          // 0x08
    float mAperture;             // 0x0C
    bool mCameraTargetIsFocDist; // 0x10
    float mFocusDistance;        // 0x14
    float mBlurStrength;         // 0x18
    bool mEnableFog;             // 0x1C
    cFogSettings mFog;           // 0x20
    int mFogRGB[3];              // 0x3C as the record has it
};

#endif

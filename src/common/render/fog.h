// fog.h: the fog of the picture. The file name is ours.
#ifndef FOG_H
#define FOG_H

// The part of a cBeastStadiumRender record that is about the fog. Its members' names are EA's; mUnk18
// is ours (evidence.tsv).
struct cFogSettings {
    int mRed;       // 0x00 0 to 255
    int mGreen;     // 0x04
    int mBlue;      // 0x08
    float mNear;    // 0x0C where it starts, from 0 to 1
    float mFar;     // 0x10 where it hides everything
    float mDensity; // 0x14 only copied
    int mUnk18;     // 0x18 only copied
};

// Sets the fog and keeps the settings.
void SetFog(const cFogSettings* fog, int enable);

// A line of the debug menu.
extern bool gDrawFog;

#endif

// choicevalues.h: cChoiceValueList, animations placed on a plane and blended by position. The file
// name and its place in the animation object are provisional.
#ifndef CHOICEVALUES_H
#define CHOICEVALUES_H

#include "common/parsable.h"

class cAnimAsset;
class cPlayer;
struct cChoice;

// One animation of the list and the position it stands for.
struct cChoiceValueEntry {
    unsigned int mNameHash;     // 0x00
    cAnimAsset* mpAsset;        // 0x04 the record with that name, once ResolveAssets has run
    float mX;                   // 0x08
    float mY;                   // 0x0C
    float mParsedX;             // 0x10 the position as the text gave it; SetX and SetY leave these
    float mParsedY;             // 0x14
};

// Animations that each stand for a position on a plane, and the triangles that join them: a point
// inside a triangle plays its three animations blended. The matrix chooser's "positions".
class cChoiceValueList : public cParsable {
public:
    cChoiceValueList();
    // Reads "count#name,x,y#...", the fixed position "x,y#" and "count#a,b,c#...", the triangles.
    virtual void Parse(const char* text, int size);
    virtual ~cChoiceValueList();
    int GetCount() const { return mCount; }
    int GetEntry(int index, cAnimAsset** asset, float* x, float* y);
    float GetX(int index) const { return mEntries[index].mX; }
    float GetY(int index) const { return mEntries[index].mY; }
    void SetX(int index, float x);
    void SetY(int index, float y);
    // Fills choice with the animations to blend at (x, y). useParsedX and useParsedY find the
    // nearest entry by the positions in the text instead of the current ones.
    int Choose(cPlayer* player, float x, float y, cChoice* choice, int useParsedX, int useParsedY);

    void ResolveAssets();

    int mCount;                  // 0x04
    cChoiceValueEntry* mEntries; // 0x08
    int mTriangleCount;          // 0x0C
    unsigned char* mTriangles;   // 0x10 three entry numbers for each triangle
    float mLastX;                // 0x14 the last position asked for, and what Choose answered
    float mLastY;                // 0x18
    cAnimAsset* mLastAssets[3];  // 0x1C
    float mLastWeights[3];       // 0x28
    int mLastCount;              // 0x34
    int mNearestOnly;            // 0x38 not 0: never blend
    float mFixedX;               // 0x3C the position used for a player with fixed animations
    float mFixedY;               // 0x40
    int mAssetsResolved;         // 0x44
};

#endif

#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

struct SHAPE;

// Partial layout through the slot tables used by the resource loaders.
class cAssetManager {
public:
    bool LoadAnimationBank(const char* name);
    bool ReleaseAnimationBank(const char* name);

    int FindFreeShapeSlot();
    int FindFreeResourceSlot();
    int FindFreeShapeWorkspaceSlot();

private:
    struct ShapeEntry {
        SHAPE* mShape;
        char mUnknown04[0x18];
    };

    char mUnknown0000[0x402C];
    ShapeEntry mShapes[1475];
    void* mResources[150];
    void* mShapeWorkspace[1450];
};

extern cAssetManager* lbl_8061E978;

#endif

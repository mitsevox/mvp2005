#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

// In progress. Only the bank registration interface used by script playback.
class cAssetManager {
public:
    bool LoadAnimationBank(const char* name);
    bool ReleaseAnimationBank(const char* name);
};

extern cAssetManager* lbl_8061E978;

#endif

#ifndef RESOURCE_MODEL_BANKS_H
#define RESOURCE_MODEL_BANKS_H

#include "common/assetmanager/assetmanager_io.h"
#include "unk/native_render_resources.h"

// Retains the model, group bindings and variable ranges copied to a render instance.
class RenderModelSnapshot {
public:
    virtual ~RenderModelSnapshot();

    RenderModelGroupSlots* GetGroupSlots() { return &mGroupSlots; }

    EAGL::Model* mModel;

private:
    typedef EAGL::Model::VariableTable::iterator VariableIterator;

    RenderModelGroupSlots mGroupSlots;
    // Three runs of the model's variables, each from its first to past its last.
    VariableIterator mFirst0;
    VariableIterator mEnd0;
    VariableIterator mFirst1;
    VariableIterator mEnd1;
    VariableIterator mFirst2;
    VariableIterator mEnd2;
};

// Stores the two indexed model lists and their loaders beside the shared archive.
class ResourceModelBanks {
public:
    RenderModelSnapshot CopyFirst(int index) const;
    RenderModelSnapshot CopySecond(int index) const;

private:
    void* mArchive;
    ResourceLoaderHandle mFirstLoader;
    RenderModelSnapshot mFirst[8];
    ResourceLoaderHandle mSecondLoader;
    RenderModelSnapshot mSecond[8];
    ResourceLoaderHandle mExtraLoader;
    RenderModelSnapshot mExtra;
};

// In progress. The model's group setup owns one visibility word per group.
struct ResourceModelVisibility {
    char mUnknown00[0xC]; // The tag-map state lies before the visibility allocation.
    int* mGroupFlags;
};

#endif

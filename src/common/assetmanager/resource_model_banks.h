#ifndef RESOURCE_MODEL_BANKS_H
#define RESOURCE_MODEL_BANKS_H

#include "common/assetmanager/assetmanager_io.h"
#include "unk/native_render_resources.h"

class RenderModelSnapshot;
struct SHAPEFILE;

extern "C" void fn_80305C30(RenderModelSnapshot* model, SHAPEFILE* shapes, int memoryClass, int);
extern "C" void fn_80305C88(RenderModelSnapshot* model, int);

// Retains the model, group bindings and variable ranges copied to a render instance.
class RenderModelSnapshot {
public:
    RenderModelSnapshot(const RenderModelSnapshot&);
    virtual ~RenderModelSnapshot();

    // Loads a model, with the textures in shapes when there are any.
    void Load(ResourceLoaderHandle* handle, const char* path, SHAPEFILE* shapes, int memoryClass);
    void SetModel(EAGL::Model* model)
    {
        mModel = 0;
        mGroupSlots.Reset();
        mModel = model;
        if (mModel) {
            mRanges[0].mFirst = mModel->GetVariableTable().find_first("IrradLight::IrradBlock");
            mRanges[0].mEnd = mModel->GetVariableTable().find_end("IrradLight::IrradBlock");
            mRanges[1].mFirst = mModel->GetVariableTable().find_first("Light");
            mRanges[1].mEnd = mModel->GetVariableTable().find_end("Light");
            mRanges[2].mFirst = mModel->GetVariableTable().find_first("ComputationIndex");
            mRanges[2].mEnd = mModel->GetVariableTable().find_end("ComputationIndex");
            fn_80305C88(this, 0);
        }
    }

    RenderModelGroupSlots* GetGroupSlots() { return &mGroupSlots; }

    EAGL::Model* mModel;

private:
    struct VariableRange {
        EAGL::Model::VariableTable::iterator mFirst;
        EAGL::Model::VariableTable::iterator mEnd;
    };

    RenderModelGroupSlots mGroupSlots;
    VariableRange mRanges[3];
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

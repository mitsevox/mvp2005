#ifndef RESOURCE_MODEL_BANKS_H
#define RESOURCE_MODEL_BANKS_H

#include "common/assetmanager/assetmanager_io.h"
#include "common/render/native_render_resources.h"

class RenderModelSnapshot;

// Finds the model's groups whose names start with one of these.
extern "C" void fn_80305C30(RenderModelSnapshot* model, const char* const* names, int count, int);
extern "C" void fn_80305C88(RenderModelSnapshot* model, int);

// Retains the model, group bindings and variable ranges copied to a render instance.
class RenderModelSnapshot {
public:
    RenderModelSnapshot() : mModel(0), mFirst0(0), mEnd0(0), mFirst1(0), mEnd1(0), mFirst2(0), mEnd2(0) {}
    virtual ~RenderModelSnapshot() {}

    // Loads a model, and finds the groups with these names when there are any.
    void Load(ResourceLoaderHandle* handle, const char* path, const char* const* names, int count);
    void Clear()
    {
        mModel = 0;
        mGroupSlots.Reset();
    }
    void SetModel(EAGL::Model* model)
    {
        Clear();
        mModel = model;
        if (mModel) {
            mFirst0 = mModel->GetVariableTable().find_first("IrradLight::IrradBlock");
            mEnd0 = mModel->GetVariableTable().find_end("IrradLight::IrradBlock");
            mFirst1 = mModel->GetVariableTable().find_first("Light");
            mEnd1 = mModel->GetVariableTable().find_end("Light");
            mFirst2 = mModel->GetVariableTable().find_first("ComputationIndex");
            mEnd2 = mModel->GetVariableTable().find_end("ComputationIndex");
            fn_80305C88(this, 0);
        }
    }

    EAGL::Model* GetModel() const { return mModel; }

    // Finds the groups whose names start with one of these.
    void FindGroups(const char* const* names, int count, int unk) { fn_80305C30(this, names, count, unk); }

    RenderModelGroupSlots* GetGroupSlots() { return &mGroupSlots; }

    // Step through the model's light variables.
    typedef EAGL::Model::VariableTable::iterator VariableIterator;
    const VariableIterator& Irradiance_begin() const { return mFirst0; }
    const VariableIterator& Irradiance_end() const { return mEnd0; }

    EAGL::Model* mModel;

private:
    RenderModelGroupSlots mGroupSlots;
    // Three runs of the model's variables, each from its first to past its last.
    VariableIterator mFirst0;
    VariableIterator mEnd0;
    VariableIterator mFirst1;
    VariableIterator mEnd1;
    VariableIterator mFirst2;
    VariableIterator mEnd2;
};

// The models of the bats and the broken bats in each of their colours, and that of the shadow.
class cBatModels {
public:
    enum { kBatColours = 8 };

    cBatModels();
    ~cBatModels();
    void Load();
    void LightModels();
    RenderModelSnapshot CopyBat(int index) const;
    RenderModelSnapshot CopyBrokenBat(int index) const;
    RenderModelSnapshot CopyBatShadow() const { return mBatShadow; }

private:
    void LoadModels(const char* path, ResourceLoaderHandle* loader, RenderModelSnapshot* models,
                    const char* const* names, int count);
    void LoadBats();
    void LoadBatShadow();

    void* mArchive;
    ResourceLoaderHandle mBatLoader;
    RenderModelSnapshot mBats[kBatColours];
    ResourceLoaderHandle mBrokenBatLoader;
    RenderModelSnapshot mBrokenBats[kBatColours];
    ResourceLoaderHandle mBatShadowLoader;
    RenderModelSnapshot mBatShadow;
};

// Which groups of one of the ballpark's models are shown. In a ballpark of owner mode a group belongs
// to one of the choices: its entry has the name of a tag and the value it is made for.
struct ResourceModelVisibility {
    struct Entry {
        int mValue;
        char mName[16];
    };

    int mEntryCount;
    Entry* mEntries;
    int* mGroupEntries; // For each of the model's groups, the number of its entry.
    int* mIsHidden;     // For each entry, whether its groups are hidden.
};

#endif

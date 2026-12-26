// actormodel.cpp: a model that is made of parts. Built inside render_all.cpp; the file name is ours.
#include "common/animation/animactor.h"
#include "common/assetmanager/skeletonnodes.h"

// Starts with no active parts and grows the node pool five at a time.
cActorModel::cActorModel() : mNodes(0, 5)
{
}

// Bends the skeleton for the first part and draws all of them.
void cActorModel::Update()
{
    bool isPosed = false;
    for (cNodeListEntry* node = mNodes.GetHead(); node; node = node->mNext) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        if (!isPosed) {
            isPosed = true;
            part->UpdatePose();
        }
        if (part->GetId() == kPartHead)
            part->DrawHead(cSkeletonNodes::sHead);
        else
            part->Draw();
    }
}

// Places the part in the active list at the caller's priority.
void cActorModel::AddPart(cActorModelPart* part, int priority)
{
    mNodes.Insert(part, priority);
}

// Returns the first active part with this id, or null when the id is absent.
cActorModelPart* cActorModel::FindPart(int id)
{
    for (cNodeListEntry* node = mNodes.GetHead(); node; node = node->mNext) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        if (part->GetId() == id)
            return part;
    }
    return 0;
}

// Returns each node to the pool before destroying the part it held.
void cActorModel::Release()
{
    cNodeListEntry* node;
    while ((node = mNodes.GetHead()) != 0) {
        cActorModelPart* part = (cActorModelPart*)node->mClient;
        mNodes.Recycle(node);
        delete part;
    }
}

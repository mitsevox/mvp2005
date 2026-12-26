// animclients.cpp: the list of everything that is animated or drawn in a scene. Each object says
// what kind it is and which scene it belongs to, and the game goes through the lists to move, draw
// and record them. Included by debug_all.cpp. The file name is ours.
#include "common/ai/scenes/scene.h"
#include "common/animation/animactor.h"
#include "common/clamp.h"
#include "gc/exception/gameloop.h"
#include "common/animation/animclientregistry.h"
#include "common/render/debugtext.h"
#include "common/render/scenerenderer.h"
#include "common/replay/timelinesamples.h"

// What draws the scenes.
cSceneRenderer gSceneRenderer;

// The short number that a recorded pose is found by.
unsigned short GetPoseTag(int nameHash);

// A client of the given kind, listed with that kind unless it is 0.
cAnimClient::cAnimClient(int kind, void* owner) : mRegistrationKind(0)
{
    InitializeRegistration(kind, owner);
}

// A client of kind 19, for the classes that name no kind.
cAnimClient::cAnimClient(void* owner) : mRegistrationKind(0)
{
    InitializeRegistration(19, owner);
}

// The kinds in the order that they are moved in each tick.
enum { kAnimUpdateKindCount = 17 };
int gAnimUpdateKinds[kAnimUpdateKindCount] = {
    17, 10, 12, 11, 13, 14, 6, 2, 3, 4, 5, 15, 16, 8, 1, 19, 18,
};
int cAnimClientRegistry::sHeads[3][kAnimKindCount];
AnimClientRegistration cAnimClientRegistry::sEntries[kAnimRegistrationCount];
cSceneBase* cAnimClientRegistry::sOwners[3];
// How many entries are in use.
int gAnimOwnerCount = 1;
// Where to start looking for a free entry.
int gFreeAnimRegistration = 1;
// Whether the picture is being drawn, and whether a tick is running.
int gDrawingAnimClients = 0;
int gUpdatingAnimClients = 0;
// Whether the models have to be got ready for the picture again.
int gAnimModelsChanged = 0;
// Whether the tick is the second half of a frame.
int gIsSecondHalfFrame = 0;

// Registers the owner and adds the client when its registration kind is nonzero.
void cAnimClient::InitializeRegistration(int kind, void* owner)
{
    RegisterAnimOwner(static_cast<cSceneBase*>(owner));
    mOwner = owner;
    if (kind && mRegistrationKind == 0) {
        RegisterKind(kind);
    }
}

// Takes the client off its list.
cAnimClient::~cAnimClient()
{
    if (mRegistrationKind) {
        Unregister();
    }
}

// Steps to the next object on the list of a kind and a scene. An index that is not above 0 starts
// at the head. Returns 0 past the end.
int StepAnimClient(int slot, int kind, int* index, cAnimClient** client)
{
    if (*index <= 0) {
        *index = cAnimClientRegistry::sHeads[slot][kind];
    } else if (cAnimClientRegistry::sEntries[*index].client
               && cAnimClientRegistry::sEntries[*index].next > 0) {
        *index = cAnimClientRegistry::sEntries[*index].next;
    } else {
        *client = 0;
        return 0;
    }
    if (*index <= 0) {
        *client = 0;
        return 0;
    }
    *client = cAnimClientRegistry::sEntries[*index].client;
    return 1;
}

// Gives a scene that is not listed yet a free slot, and puts it on the list of kind 17.
extern "C" void RegisterAnimOwner(cSceneBase* scene)
{
    if (scene && GetRegisteredAnimOwnerIndex(scene) < 0) {
        int slot = 1;
        do {
            if (cAnimClientRegistry::sOwners[slot] == 0) {
                cAnimClientRegistry::sOwners[slot] = scene;
                ++gAnimOwnerCount;
                scene->InitializeRegistration(17, scene);
                return;
            }
        } while (++slot <= 2);
    }
}

// Clears the owner's registration heads and removes its slot.
extern "C" void UnregisterAnimOwner(cSceneBase* scene)
{
    if (scene) {
        int slot = FindAnimOwnerSlot(scene);
        scene->Unregister();
        if (slot >= 0) {
            for (int kind = 0; kind < kAnimKindCount; ++kind) {
                cAnimClientRegistry::sHeads[slot][kind] = 0;
            }
            cAnimClientRegistry::sOwners[slot] = 0;
            --gAnimOwnerCount;
        }
    }
}

// Nonzero owner numbers count occupied slots. Zero denotes no owner.
extern "C" cSceneBase* GetRegisteredAnimOwner(int index)
{
    if (index == 0) {
        return 0;
    }
    int count = 0;
    for (int slot = 1; slot <= 2; ++slot) {
        cSceneBase* scene = cAnimClientRegistry::sOwners[slot];
        if (scene) {
            ++count;
        }
        if (count == index) {
            return scene;
        }
    }
    return 0;
}

// Finds the owner's ordinal among occupied slots. An unknown owner has no ordinal.
extern "C" int GetRegisteredAnimOwnerIndex(cSceneBase* scene)
{
    if (scene == 0) {
        return 0;
    }
    int count = 0;
    for (int slot = 1; slot <= 2; ++slot) {
        cSceneBase* entry = cAnimClientRegistry::sOwners[slot];
        if (entry) {
            ++count;
        }
        if (entry == scene) {
            return count;
        }
    }
    return -1;
}

// Resolves an owner to its fixed table slot. The default owner uses slot zero.
extern "C" int FindAnimOwnerSlot(void* owner)
{
    if (owner == 0) {
        return 0;
    }
    for (int slot = 0; slot < 3; ++slot) {
        if (cAnimClientRegistry::sOwners[slot] == owner) {
            return slot;
        }
    }
    return -1;
}

// Puts the object at the end of the list of its kind.
void cAnimClient::RegisterKind(int kind)
{
    mRegistrationKind = kind;
    int slot = FindAnimOwnerSlot(mOwner);
    int index = -1;
    int last = -1;
    cAnimClient* client;
    while (1) {
        if (!StepAnimClient(slot, kind, &index, &client)) {
            index = FindFreeRegistration();
            if (last <= 0)
                cAnimClientRegistry::sHeads[slot][kind] = index;
            else
                cAnimClientRegistry::sEntries[last].next = index;
            cAnimClientRegistry::sEntries[index].client = this;
            cAnimClientRegistry::sEntries[index].next = 0;
            break;
        }
        last = index;
    }
}

// Takes the object off the list of its kind. Its place is the next one given out, unless an earlier
// one is free.
void cAnimClient::Unregister()
{
    int slot = FindAnimOwnerSlot(mOwner);
    if (slot >= 0) {
        int kind = mRegistrationKind;
        int index = -1;
        int previous = -1;
        cAnimClient* client;
        while (1) {
            if (StepAnimClient(slot, kind, &index, &client)) {
                if (client == this) {
                    int next = cAnimClientRegistry::sEntries[index].next;
                    if (previous > 0)
                        cAnimClientRegistry::sEntries[previous].next = next;
                    else
                        cAnimClientRegistry::sHeads[slot][kind] = next;
                    cAnimClientRegistry::sEntries[index].client = 0;
                    cAnimClientRegistry::sEntries[index].next = 0;
                    break;
                }
                previous = index;
            } else {
                break;
            }
        }
        if (index > 0 && index < gFreeAnimRegistration)
            gFreeAnimRegistration = index;
    }
}

// Moves everything in a scene forward by a tick, whatever kinds it is given. The ticks alternate
// between the two halves of a frame at 30 frames a second.
void UpdateAnimClients(const int* kinds, int count, int owner)
{
    gUpdatingAnimClients = 1;
    int slot = FindAnimOwnerSlot(GetRegisteredAnimOwner(owner));
    GetDebugLines()->Clear(GetRegisteredAnimOwner(owner));
    cSceneBase* scene = GetRegisteredAnimOwner(owner);
    if (scene)
        gIsSecondHalfFrame = scene->mFrameCount & 1;
    int* heads = cAnimClientRegistry::sHeads[slot];
    for (int i = 0; i < kAnimUpdateKindCount; ++i) {
        int index = heads[gAnimUpdateKinds[i]];
        while (index > 0) {
            AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
            int next = 0;
            cAnimClient* client = entry->client;
            if (client) {
                gFrameStep = 1;
                if (!gIsSecondHalfFrame)
                    client->UpdateFirstHalf();
                else
                    client->UpdateSecondHalf();
                next = entry->next;
            }
            index = next;
        }
    }
    gFrameStep = 1;
    gUpdatingAnimClients = 0;
}

// Moves everything in a scene forward by a tick.
void UpdateAnimOwner(int owner)
{
    UpdateAnimClients(gAnimUpdateKinds, kAnimUpdateKindCount, owner);
}

// Records how everything in a scene stands, for the replays.
void RecordAnimOwner(int owner)
{
    cSceneBase* scene = GetRegisteredAnimOwner(owner);
    int slot = FindAnimOwnerSlot(scene);
    if (scene) {
        cTimelineSamples* samples = &scene->mSamples;
        TimelineChunk* first = samples->BeginSample();
        TimelineChunk* chunk = first;
        TimelineChunk* end = first;
        int* heads = cAnimClientRegistry::sHeads[slot];
        for (int i = 0; i < gDrawnAnimKindCount; ++i) {
            int index = heads[gDrawnAnimKinds[i]];
            while (index > 0) {
                AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                int next = 0;
                cAnimClient* client = entry->client;
                if (client) {
                    if (client->GetNameHash()) {
                        chunk->mTag = GetPoseTag(client->GetNameHash());
                        end = (TimelineChunk*)chunk->GetData();
                        end->Terminate();
                        if (client->SavePose((unsigned int**)&end)) {
                            chunk->SetSizeAndTerminate((char*)end - (char*)chunk);
                            chunk = chunk->Next();
                        }
                    }
                    next = entry->next;
                }
                index = next;
            }
        }
        chunk->Terminate();
        samples->CaptureSample(first, scene->mFrameCount, 0.0f);
    }
}

// Poses everything in each scene for the times that the scene's layers show. A layer at the back or
// the front that shows the main layer's time takes the main layer's poses.
void PoseAnimClients()
{
    for (int owner = 1; owner < gAnimOwnerCount; ++owner) {
        cSceneBase* scene = GetRegisteredAnimOwner(owner);
        cPresentationView* layer = scene->GetLayer(cSceneBase::kMainLayer);
        float time = -1.0f;
        if (layer) {
            time = layer->GetTime();
            PoseAnimOwner(owner, cSceneBase::kMainLayer, 0);
        }
        layer = scene->GetLayer(cSceneBase::kJumboLayer);
        if (layer && layer->mVisible) {
            if (layer->GetTime() == time) {
                int* heads = cAnimClientRegistry::sHeads[owner];
                for (int i = 0; i < gDrawnAnimKindCount; ++i) {
                    int index = heads[gDrawnAnimKinds[i]];
                    while (index > 0) {
                        AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                        int next = 0;
                        cAnimClient* client = entry->client;
                        if (client) {
                            client->CopyTrack(cSceneBase::kJumboLayer);
                            next = entry->next;
                        }
                        index = next;
                    }
                }
            } else {
                PoseAnimOwner(owner, cSceneBase::kJumboLayer, 0);
            }
        }
        layer = scene->GetLayer(cSceneBase::kInsetLayer);
        if (layer && layer->mVisible) {
            if (layer->GetTime() == time) {
                int* heads = cAnimClientRegistry::sHeads[owner];
                for (int i = 0; i < gDrawnAnimKindCount; ++i) {
                    int index = heads[gDrawnAnimKinds[i]];
                    while (index > 0) {
                        AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                        int next = 0;
                        cAnimClient* client = entry->client;
                        if (client) {
                            client->CopyTrack(cSceneBase::kInsetLayer);
                            next = entry->next;
                        }
                        index = next;
                    }
                }
            } else {
                PoseAnimOwner(owner, cSceneBase::kInsetLayer, 0);
            }
        }
    }
}

// Poses everything in a scene for the time that one of its layers shows, between the two recorded
// frames around that time. Layer -1 is the main one. With useNewest the time is that of the newest
// recording.
void PoseAnimOwner(int owner, int track, int useNewest)
{
    if (track == -1)
        track = cSceneBase::kMainLayer;
    cSceneBase* scene = GetRegisteredAnimOwner(owner);
    cPresentationView* layer = scene->GetLayer(track);
    int slot = FindAnimOwnerSlot(scene);
    const float kHighest = 0.9999f;
    const float kLowest = 0.0001f;
    if (scene) {
        int frame;
        float frames;
        float fraction;
        float offset = 0.0f;
        if (!useNewest) {
            frames = layer->GetTime() * 60.0f;
            float base = (int)(frames * 0.5f) * 2;
            offset = frames - base;
            fraction = offset * 0.5f;
            frame = (int)base;
            int isBefore;
            int isAfter;
            scene->mSamples.ClampFrame(&frame, &isBefore, &isAfter);
            if (isBefore) {
                offset = fraction = kLowest;
            } else if (isAfter) {
                frame -= 2;
                fraction = kHighest;
                offset = 1.0f + kHighest;
            }
        } else {
            frame = scene->mSamples.GetLastFrame(0) - 1;
            fraction = kHighest;
        }
        fraction = CLAMP(fraction, 0.0f, kHighest);
        int count;
        TimelinePosePair* poses = scene->mSamples.GetPoses(frame, &count, fraction);
        int* heads = cAnimClientRegistry::sHeads[slot];
        for (int i = 0; i < gDrawnAnimKindCount; ++i) {
            int index = heads[gDrawnAnimKinds[i]];
            while (index > 0) {
                AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                int next = 0;
                cAnimClient* client = entry->client;
                if (client) {
                    int hash = client->GetNameHash();
                    TimelineChunk* from = 0;
                    TimelineChunk* to = 0;
                    float fromTime = 0.0f;
                    float toTime = 0.0f;
                    if (hash) {
                        unsigned short tag = hash ^ (hash >> 16);
                        for (int j = 0; j < count; ++j) {
                            if (poses[j][POSE_BEFORE].mTag == tag) {
                                from = poses[j][POSE_BEFORE].mChunk;
                                fromTime = poses[j][POSE_BEFORE].mTime;
                                if (poses[j][POSE_AFTER].mTag == tag) {
                                    to = poses[j][POSE_AFTER].mChunk;
                                    toTime = poses[j][POSE_AFTER].mTime;
                                }
                                break;
                            }
                        }
                        float weight;
                        if (fraction < 0.00001f && from) {
                            weight = 0.0f;
                            client->SetTrack(track, (unsigned int*)from->GetData(), (unsigned int*)from->GetData(), weight);
                        } else if (fraction > kHighest && to) {
                            weight = 1.0f;
                            client->SetTrack(track, (unsigned int*)to->GetData(), (unsigned int*)to->GetData(), weight);
                        } else if (from && to) {
                            weight = (offset - fromTime) / (toTime - fromTime);
                            weight = CLAMP(weight, 0.0f, 1.0f);
                            client->SetTrack(track, (unsigned int*)from->GetData(), (unsigned int*)to->GetData(), weight);
                        } else if (from && layer->GetTime() <= scene->GetFrameTime()) {
                            weight = 0.0f;
                            client->SetTrack(track, (unsigned int*)from->GetData(), (unsigned int*)from->GetData(), weight);
                        } else {
                            client->ClearTrack(track);
                        }
                    }
                    next = entry->next;
                }
                index = next;
            }
        }
    }
}

// Records the object's pose by itself, as of seconds into the game.
void cAnimClient::RecordPose(float seconds)
{
    float frames = seconds * 60.0f;
    int frame = (int)frames;
    float rest = frames - frame;
    if (GetNameHash()) {
        TimelineChunk* first = gFirstGameLoop->GetPoseScratch();
        first->Terminate();
        TimelineChunk* chunk = first;
        TimelineChunk* end = first;
        chunk->mTag = GetPoseTag(GetNameHash());
        end = (TimelineChunk*)chunk->GetData();
        end->Terminate();
        if (SavePose((unsigned int**)&end)) {
            chunk->SetSizeAndTerminate((char*)end - (char*)chunk);
            chunk = chunk->Next();
            chunk->Terminate();
            GetScene()->mSamples.CaptureSample(first, frame, rest);
        }
    }
}

// The upper and lower halves of the hash, mixed into one.
inline unsigned short GetPoseTag(int nameHash)
{
    return (nameHash >> 16) ^ nameHash;
}

// Draws the picture: every scene, layer by layer.
void DrawAnimOwners()
{
    gDrawingAnimClients = 1;
    gSceneRenderer.Draw(gAnimModelsChanged);
    gAnimModelsChanged = 0;
    gDrawingAnimClients = 0;
}

// Has everything in every scene get its model ready to be drawn, whatever track it is drawn from.
void PrepareAnimModels()
{
    for (int slot = 0; slot < 3; ++slot) {
        if (slot > 0) {
            cSceneBase* scene = GetRegisteredAnimOwner(slot);
            if (scene) {
                scene->mDrawnLayer = scene->GetLayer(cSceneBase::kMainLayer);
                scene->mDrawnTrack = 1;
            }
        }
        int* heads = cAnimClientRegistry::sHeads[slot];
        for (int i = 0; i < gDrawnAnimKindCount; ++i) {
            int index = heads[gDrawnAnimKinds[i]];
            while (index > 0) {
                AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                int next = 0;
                cAnimClient* client = entry->client;
                if (client) {
                    client->PrepareModel(-1);
                    next = entry->next;
                }
                index = next;
            }
        }
    }
}

// Has everything in every scene bring itself up to date when the game jumps on: a new batter, a new
// play, a new half inning.
void RefreshAnimClients()
{
    for (int slot = 0; slot < 3; ++slot) {
        int* heads = cAnimClientRegistry::sHeads[slot];
        for (int i = 0; i < kAnimUpdateKindCount; ++i) {
            int index = heads[gAnimUpdateKinds[i]];
            while (index > 0) {
                AnimClientRegistration* entry = &cAnimClientRegistry::sEntries[index];
                int next = 0;
                cAnimClient* client = entry->client;
                if (client) {
                    client->RefreshClient();
                    next = entry->next;
                }
                index = next;
            }
        }
    }
    MarkAnimModelsChanged();
}

// Has the models got ready again before the next picture is drawn.
void MarkAnimModelsChanged()
{
    gAnimModelsChanged = 1;
}

// Draws one scene's main layer by itself.
void DrawAnimOwner(cTPScene* scene)
{
    gSceneRenderer.DrawScene(scene);
}

// Finds an entry that nothing uses, first from the lowest one given back and then
// from the start of the table. Returns 0 when the table is full.
int cAnimClient::FindFreeRegistration()
{
    for (int index = gFreeAnimRegistration; index < kAnimRegistrationCount; ++index) {
        if (cAnimClientRegistry::sEntries[index].client == 0) {
            return index;
        }
    }
    for (int index = 0; index < kAnimRegistrationCount; ++index) {
        if (cAnimClientRegistry::sEntries[index].client == 0) {
            return index;
        }
    }
    return 0;
}

// animclientregistry.h: the lists of everything that is animated or drawn in a scene
// (animclients.cpp). Names are ours (evidence.tsv).
#ifndef ANIMCLIENTREGISTRY_H
#define ANIMCLIENTREGISTRY_H

class cAnimClient;
class cSceneBase;
class cTPScene;

// An occupied entry holds a client and the index of the next client in its list.
struct AnimClientRegistration {
    cAnimClient* client;
    int next;
};

// How many kinds of client there are, and how many clients there can be at once.
enum { kAnimKindCount = 20, kAnimRegistrationCount = 250 };

class cAnimClientRegistry {
public:
    // The first entry of the list of each kind, for no scene and for each of the two scenes. 0 is an
    // empty list.
    static int sHeads[3][kAnimKindCount];
    static AnimClientRegistration sEntries[kAnimRegistrationCount];
    // The two scenes, from the second place on.
    static cSceneBase* sOwners[3];
};
// How many places of the table above are taken, counting the one for no scene.
extern int gAnimOwnerCount;
// Whether the clients are being moved.
extern int gUpdatingAnimClients;
// The kinds of the objects that are drawn, in order.
extern int gDrawnAnimKinds[18];
extern const int gDrawnAnimKindCount;

// The scenes by number, from 1. The number 0 is no scene, and -1 is a scene that is not listed.
extern "C" cSceneBase* GetRegisteredAnimOwner(int index);
extern "C" int GetRegisteredAnimOwnerIndex(cSceneBase* scene);
extern "C" void RegisterAnimOwner(cSceneBase* scene);
extern "C" void UnregisterAnimOwner(cSceneBase* scene);
extern "C" int FindAnimOwnerSlot(void* owner);

// Move, record and pose everything in a scene.
void UpdateAnimOwner(int owner);
void RecordAnimOwner(int owner);
void PoseAnimClients();
void PoseAnimOwner(int owner, int track, int useNewest);

// Draw every scene, or one scene by itself.
void DrawAnimOwners();
void DrawAnimOwner(cTPScene* scene);
void PrepareAnimModels();
void MarkAnimModelsChanged();
void RefreshAnimClients();

#endif

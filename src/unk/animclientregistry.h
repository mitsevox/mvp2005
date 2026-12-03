#ifndef UNK_ANIMCLIENTREGISTRY_H
#define UNK_ANIMCLIENTREGISTRY_H

class cAnimClient;

// An occupied entry holds a client and the index of the next client in its list.
struct AnimClientRegistration {
    cAnimClient* client;
    int next;
};

#endif
